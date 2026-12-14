#include "core/RollbackManager.h"

#include "core/LayoutManager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>

namespace dscale {

RollbackManager::RollbackManager(DisplayBackend *backend, EventWatcher *watcher, QObject *parent)
    : QObject(parent),
      backend_(backend),
      watcher_(watcher),
      stateDir_(resolveDefaultStateDir()),
      watchdogExe_(resolveWatchdogBinaryPath()) {
    tickTimer_.setInterval(250);
    connect(&tickTimer_, &QTimer::timeout, this, &RollbackManager::onTickTimer);
    if (watcher_) {
        connect(watcher_,
                &EventWatcher::snapshotChanged,
                this,
                &RollbackManager::onExternalSnapshotChanged);
    }
}

RollbackManager::~RollbackManager() {
    // Note: If active_ is still true when RollbackManager is destroyed (e.g. abnormal window/app
    // teardown without confirm), we intentionally let the IPC socket close without sending CONFIRM
    // so dscale-watchdog immediately restores the saved snapshot!
    tickTimer_.stop();
    if (watchdogSocket_) {
        watchdogSocket_->disconnectFromServer();
        watchdogSocket_ = nullptr;
    }
    if (ipcServer_) {
        ipcServer_->close();
    }
    if (watchdogProc_) {
        // Detach or wait briefly for watchdog to finish emergency rollback
        if (active_) {
            watchdogProc_->waitForFinished(3000);
        }
    }
}

void RollbackManager::setStateDir(const QString &stateDirPath) {
    stateDir_ = stateDirPath;
}

void RollbackManager::setWatchdogExecutable(const QString &exePath) {
    watchdogExe_ = exePath;
}

void RollbackManager::setMockStateFileForWatchdog(const QString &mockStateFile) {
    mockStateFile_ = mockStateFile;
}

QString RollbackManager::resolveDefaultStateDir() {
    QString base = qEnvironmentVariable("XDG_STATE_HOME");
    if (base.isEmpty()) {
        base = QDir::homePath() + QStringLiteral("/.local/state");
    }
    return base + QStringLiteral("/dscale");
}

QString RollbackManager::resolveWatchdogBinaryPath() {
    const QString envOverride = qEnvironmentVariable("DSCALE_WATCHDOG_BIN");
    if (!envOverride.isEmpty() && QFileInfo::exists(envOverride)) {
        return envOverride;
    }

    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList candidates = {
        appDir + QStringLiteral("/dscale-watchdog"),
        appDir + QStringLiteral("/../watchdog/dscale-watchdog"),
        QStringLiteral("/usr/libexec/dscale/dscale-watchdog"),
        QStringLiteral("/usr/lib/x86_64-linux-gnu/dscale/dscale-watchdog"),
        QStringLiteral("/usr/lib/dscale/dscale-watchdog"),
    };
    for (const QString &cand : candidates) {
        if (QFileInfo(cand).isExecutable()) {
            return QFileInfo(cand).canonicalFilePath();
        }
    }
    return appDir + QStringLiteral("/dscale-watchdog");
}

int RollbackManager::remainingSeconds() const {
    if (!active_) {
        return 0;
    }
    const qint64 elapsedMs = monotonicTimer_.elapsed();
    const qint64 totalMs = static_cast<qint64>(timeoutSeconds_) * 1000;
    if (elapsedMs >= totalMs) {
        return 0;
    }
    return static_cast<int>((totalMs - elapsedMs + 999) / 1000);
}

ResultStatus RollbackManager::beginScaleTransaction(const QMap<QString, int> &requestedScales,
                                                    int timeoutSeconds,
                                                    bool allowOverwriteCustomMatrix,
                                                    const LayoutDraft &layout) {
    if (active_) {
        return ResultStatus::failure(
            ErrorCode::TransactionInProgress,
            QCoreApplication::translate("RollbackManager",
                                        "Já existe uma alteração de escala aguardando confirmação."));
    }

    QDir().mkpath(stateDir_);
    QFile::setPermissions(stateDir_,
                          QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);

    auto lock = std::make_unique<QLockFile>(stateDir_ + QStringLiteral("/transaction.lock"));
    lock->setStaleLockTime(30000);
    if (!lock->tryLock(100)) {
        return ResultStatus::failure(
            ErrorCode::TransactionInProgress,
            QCoreApplication::translate(
                "RollbackManager",
                "Outra instância do DScale está executando uma transação de vídeo."));
    }

    const SnapshotReadResult curRead = backend_->readSnapshot(false);
    if (!curRead.status.ok()) {
        return curRead.status;
    }

    const PlanOutcome planOut =
        LayoutManager::buildScalePlan(curRead.snapshot, requestedScales, allowOverwriteCustomMatrix, layout);
    if (!planOut.status.ok()) {
        return planOut.status;
    }

    token_ = QUuid::createUuid().toString(QUuid::Id128);
    snapshotFilePath_ = stateDir_ + QStringLiteral("/snapshot_%1.json").arg(token_);

    {
        QSaveFile sf(snapshotFilePath_);
        if (!sf.open(QIODevice::WriteOnly)) {
            return ResultStatus::failure(
                ErrorCode::StorageError,
                QCoreApplication::translate("RollbackManager",
                                            "Falha ao gravar snapshot de segurança em '%1'.")
                    .arg(snapshotFilePath_));
        }
        sf.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
        QJsonObject payload;
        payload[QStringLiteral("token")] = token_;
        payload[QStringLiteral("snapshot")] = curRead.snapshot.toJson(true);
        sf.write(QJsonDocument(payload).toJson(QJsonDocument::Compact));
        if (!sf.commit()) {
            return ResultStatus::failure(
                ErrorCode::StorageError,
                QCoreApplication::translate("RollbackManager",
                                            "Falha no commit atômico do snapshot de segurança."));
        }
    }

    if (!QFileInfo(watchdogExe_).isExecutable()) {
        QFile::remove(snapshotFilePath_);
        return ResultStatus::failure(
            ErrorCode::WatchdogStartFailed,
            QCoreApplication::translate(
                "RollbackManager",
                "Executável de proteção '%1' não encontrado. Nenhuma alteração foi aplicada.")
                .arg(watchdogExe_));
    }

    const QString serverName =
        QStringLiteral("dscale-wd-%1-%2").arg(QCoreApplication::applicationPid()).arg(token_.left(12));
    QLocalServer::removeServer(serverName);
    ipcServer_ = std::make_unique<QLocalServer>();
    ipcServer_->setSocketOptions(QLocalServer::UserAccessOption);
    if (!ipcServer_->listen(serverName)) {
        QFile::remove(snapshotFilePath_);
        return ResultStatus::failure(
            ErrorCode::WatchdogStartFailed,
            QCoreApplication::translate("RollbackManager",
                                        "Falha ao criar canal IPC do watchdog: %1")
                .arg(ipcServer_->errorString()));
    }

    timeoutSeconds_ = std::clamp(timeoutSeconds, 1, 60);
    watchdogProc_ = std::make_unique<QProcess>();
    QStringList wdArgs = {
        QStringLiteral("--snapshot"),
        snapshotFilePath_,
        QStringLiteral("--socket"),
        ipcServer_->fullServerName(),
        QStringLiteral("--token"),
        token_,
        QStringLiteral("--timeout-ms"),
        QString::number(timeoutSeconds_ * 1000),
    };
    if (!mockStateFile_.isEmpty()) {
        wdArgs << QStringLiteral("--mock-state") << mockStateFile_;
    }

    watchdogProc_->start(watchdogExe_, wdArgs);
    if (!watchdogProc_->waitForStarted(2000)) {
        ipcServer_->close();
        QFile::remove(snapshotFilePath_);
        return ResultStatus::failure(
            ErrorCode::WatchdogStartFailed,
            QCoreApplication::translate("RollbackManager",
                                        "Não foi possível iniciar o processo dscale-watchdog."));
    }

    if (!ipcServer_->waitForNewConnection(2500)) {
        watchdogProc_->kill();
        watchdogProc_->waitForFinished(1000);
        ipcServer_->close();
        QFile::remove(snapshotFilePath_);
        return ResultStatus::failure(
            ErrorCode::WatchdogStartFailed,
            QCoreApplication::translate("RollbackManager",
                                        "Timeout aguardando conexão inicial do dscale-watchdog."));
    }

    watchdogSocket_ = ipcServer_->nextPendingConnection();
    if (!watchdogSocket_ || !watchdogSocket_->waitForReadyRead(2000)) {
        watchdogProc_->kill();
        watchdogProc_->waitForFinished(1000);
        ipcServer_->close();
        QFile::remove(snapshotFilePath_);
        return ResultStatus::failure(
            ErrorCode::WatchdogStartFailed,
            QCoreApplication::translate("RollbackManager",
                                        "Watchdog não sinalizou prontidão antes da escrita."));
    }

    const QByteArray readyLine = watchdogSocket_->readLine().trimmed();
    if (readyLine != QByteArrayLiteral("READY")) {
        watchdogProc_->kill();
        watchdogProc_->waitForFinished(1000);
        ipcServer_->close();
        QFile::remove(snapshotFilePath_);
        return ResultStatus::failure(
            ErrorCode::WatchdogStartFailed,
            QCoreApplication::translate("RollbackManager",
                                        "Resposta inesperada do dscale-watchdog."));
    }

    preSnapshot_ = curRead.snapshot;
    lockFile_ = std::move(lock);

    connect(watchdogProc_.get(),
            qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this,
            &RollbackManager::onWatchdogFinished);

    if (watcher_) {
        watcher_->beginOwnTransaction();
    }
    const ResultStatus applyRes = backend_->applyPlan(planOut.plan);
    if (watcher_) {
        watcher_->endOwnTransaction();
    }

    if (!applyRes.ok()) {
        // Immediate rollback on partial or full failure!
        if (watchdogSocket_ && watchdogSocket_->state() == QLocalSocket::ConnectedState) {
            watchdogSocket_->write("REVERT " + token_.toUtf8() + "\n");
            watchdogSocket_->flush();
        }
        if (watchdogProc_) {
            watchdogProc_->waitForFinished(3000);
        }
        if (watcher_) {
            watcher_->beginOwnTransaction();
        }
        backend_->restoreSnapshot(preSnapshot_);
        if (watcher_) {
            watcher_->endOwnTransaction();
        }
        cleanupTransactionFiles();
        return applyRes;
    }

    active_ = true;
    monotonicTimer_.start();
    tickTimer_.start();

    Q_EMIT confirmationStarted(timeoutSeconds_, planOut.plan.warnings);
    Q_EMIT countdownTick(timeoutSeconds_);
    return ResultStatus::success();
}

ResultStatus RollbackManager::confirmTransaction() {
    if (!active_) {
        return ResultStatus::success();
    }

    active_ = false;
    tickTimer_.stop();

    if (watchdogSocket_ && watchdogSocket_->state() == QLocalSocket::ConnectedState) {
        watchdogSocket_->write("CONFIRM " + token_.toUtf8() + "\n");
        watchdogSocket_->flush();
        watchdogSocket_->waitForBytesWritten(1000);
    }

    if (watchdogProc_) {
        disconnect(watchdogProc_.get(), nullptr, this, nullptr);
        watchdogProc_->waitForFinished(2500);
    }

    cleanupTransactionFiles();

    const SnapshotReadResult post = backend_->readSnapshot(false);
    Q_EMIT transactionConfirmed(post.status.ok() ? post.snapshot : preSnapshot_);
    return ResultStatus::success();
}

ResultStatus RollbackManager::revertTransaction(const QString &reason) {
    if (!active_) {
        return ResultStatus::success();
    }

    active_ = false;
    tickTimer_.stop();

    if (watcher_) {
        watcher_->beginOwnTransaction();
    }

    // Instruct watchdog to revert AND verify restoration
    if (watchdogSocket_ && watchdogSocket_->state() == QLocalSocket::ConnectedState) {
        watchdogSocket_->write("REVERT " + token_.toUtf8() + "\n");
        watchdogSocket_->flush();
        watchdogSocket_->waitForBytesWritten(500);
    }

    if (watchdogProc_) {
        disconnect(watchdogProc_.get(), nullptr, this, nullptr);
        if (!watchdogProc_->waitForFinished(3000)) {
            watchdogProc_->kill();
            watchdogProc_->waitForFinished(500);
            backend_->restoreSnapshot(preSnapshot_);
        }
    } else {
        backend_->restoreSnapshot(preSnapshot_);
    }

    if (watcher_) {
        watcher_->endOwnTransaction();
    }

    cleanupTransactionFiles();

    const SnapshotReadResult restored = backend_->readSnapshot(false);
    const QString msg = reason.isEmpty()
                            ? QCoreApplication::translate("RollbackManager",
                                                          "Configuração anterior restaurada.")
                            : reason;
    Q_EMIT transactionReverted(msg, restored.status.ok() ? restored.snapshot : preSnapshot_);
    return ResultStatus::success();
}

ResultStatus RollbackManager::emergencyResetTo100(bool requireConfirmation, int timeoutSeconds) {
    if (active_) {
        revertTransaction(QCoreApplication::translate(
            "RollbackManager", "Transação pendente cancelada antes do reset para 100%."));
    }

    const SnapshotReadResult cur = backend_->readSnapshot(false);
    if (!cur.status.ok()) {
        return cur.status;
    }

    QMap<QString, int> scales;
    for (const auto &o : cur.snapshot.activeOutputs()) {
        if (!o.isMirrored && !o.sharesCrtc) {
            scales[o.name] = 100;
        }
    }

    if (scales.isEmpty()) {
        return ResultStatus::failure(
            ErrorCode::OutputInactiveOrDisconnected,
            QCoreApplication::translate("RollbackManager",
                                        "Nenhuma saída independente ativa para restaurar a 100%."));
    }

    const ResultStatus txRes = beginScaleTransaction(scales, timeoutSeconds, true);
    if (!txRes.ok()) {
        return txRes;
    }

    if (!requireConfirmation) {
        return confirmTransaction();
    }
    return ResultStatus::success();
}

void RollbackManager::onTickTimer() {
    if (!active_) {
        return;
    }
    const int rem = remainingSeconds();
    Q_EMIT countdownTick(rem);
    if (rem <= 0) {
        revertTransaction(QCoreApplication::translate(
            "RollbackManager",
            "Tempo de confirmação expirado (15 s). Configuração anterior restaurada."));
    }
}

void RollbackManager::onExternalSnapshotChanged(const DisplaySnapshot & /*snapshot*/,
                                                DisplayChangeFlags changes,
                                                bool externalChange) {
    if (!active_ || !externalChange) {
        return;
    }
    if (changes.testFlag(DisplayChangeFlag::TopologyChanged)) {
        revertTransaction(QCoreApplication::translate(
            "RollbackManager",
            "Conexão de monitores mudou durante a confirmação (hotplug). Estado seguro restaurado."));
    }
}

void RollbackManager::onWatchdogFinished(int exitCode, QProcess::ExitStatus /*exitStatus*/) {
    if (!active_) {
        return;
    }
    // Watchdog exited on its own (e.g., monotonic timeout fired inside watchdog first)
    active_ = false;
    tickTimer_.stop();
    if (watcher_) {
        watcher_->endOwnTransaction();
    }
    cleanupTransactionFiles();
    const SnapshotReadResult restored = backend_->readSnapshot(false);
    const QString msg = (exitCode == 2)
                            ? QCoreApplication::translate(
                                  "RollbackManager",
                                  "Watchdog restaurou a configuração anterior por tempo esgotado.")
                            : QCoreApplication::translate(
                                  "RollbackManager",
                                  "Watchdog encerrou inesperadamente; estado verificado.");
    Q_EMIT transactionReverted(msg, restored.status.ok() ? restored.snapshot : preSnapshot_);
}

void RollbackManager::cleanupTransactionFiles() {
    if (watchdogSocket_) {
        watchdogSocket_->close();
        watchdogSocket_ = nullptr;
    }
    if (ipcServer_) {
        const QString name = ipcServer_->serverName();
        ipcServer_->close();
        if (!name.isEmpty()) {
            QLocalServer::removeServer(name);
        }
        ipcServer_.reset();
    }
    watchdogProc_.reset();
    if (!snapshotFilePath_.isEmpty()) {
        QFile::remove(snapshotFilePath_);
        snapshotFilePath_.clear();
    }
    token_.clear();
    if (lockFile_) {
        lockFile_->unlock();
        lockFile_.reset();
    }
}

} // namespace dscale
