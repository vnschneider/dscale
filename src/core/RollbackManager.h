#pragma once

#include "backend/DisplayBackend.h"
#include "core/EventWatcher.h"
#include "core/LayoutManager.h"

#include <QElapsedTimer>
#include <QLocalServer>
#include <QLocalSocket>
#include <QLockFile>
#include <QMap>
#include <QObject>
#include <QProcess>
#include <QTimer>
#include <memory>

namespace dscale {

class RollbackManager : public QObject {
    Q_OBJECT

public:
    explicit RollbackManager(DisplayBackend *backend,
                             EventWatcher *watcher = nullptr,
                             QObject *parent = nullptr);
    ~RollbackManager() override;

    void setStateDir(const QString &stateDirPath);
    void setWatchdogExecutable(const QString &exePath);
    void setMockStateFileForWatchdog(const QString &mockStateFile);

    bool isTransactionActive() const { return active_; }
    int remainingSeconds() const;
    QString activeToken() const { return token_; }
    const DisplaySnapshot &preTransactionSnapshot() const { return preSnapshot_; }

    // Starts out-of-process watchdog, applies scale changes transactionally, and enters
    // the confirmation countdown (default 15s). Does NOT persist anything until confirm()!
    ResultStatus beginScaleTransaction(const QMap<QString, int> &requestedScales,
                                       int timeoutSeconds = kConfirmationTimeoutSeconds,
                                       bool allowOverwriteCustomMatrix = true,
                                       const LayoutDraft &layout = {});

    ResultStatus confirmTransaction();
    ResultStatus revertTransaction(const QString &reason = QString());

    // Immediate emergency reset to 100% across all active non-mirrored outputs (with verification)
    ResultStatus emergencyResetTo100(bool requireConfirmation = false,
                                     int timeoutSeconds = kConfirmationTimeoutSeconds);

    static QString resolveDefaultStateDir();
    static QString resolveWatchdogBinaryPath();

Q_SIGNALS:
    void confirmationStarted(int timeoutSeconds, const QStringList &warnings);
    void countdownTick(int remainingSeconds);
    void transactionConfirmed(const dscale::DisplaySnapshot &confirmedSnapshot);
    void transactionReverted(const QString &reason, const dscale::DisplaySnapshot &restoredSnapshot);

private Q_SLOTS:
    void onTickTimer();
    void onExternalSnapshotChanged(const dscale::DisplaySnapshot &snapshot,
                                   dscale::DisplayChangeFlags changes,
                                   bool externalChange);
    void onWatchdogFinished(int exitCode, QProcess::ExitStatus exitStatus);

private:
    void cleanupTransactionFiles();

    DisplayBackend *backend_{nullptr};
    EventWatcher *watcher_{nullptr};
    QString stateDir_;
    QString watchdogExe_;
    QString mockStateFile_;

    bool active_{false};
    int timeoutSeconds_{kConfirmationTimeoutSeconds};
    QElapsedTimer monotonicTimer_;
    QTimer tickTimer_;
    QString token_;
    QString snapshotFilePath_;
    DisplaySnapshot preSnapshot_;

    std::unique_ptr<QLockFile> lockFile_;
    std::unique_ptr<QLocalServer> ipcServer_;
    QLocalSocket *watchdogSocket_{nullptr};
    std::unique_ptr<QProcess> watchdogProc_;
};

} // namespace dscale
