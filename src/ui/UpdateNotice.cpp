#include "ui/UpdateNotice.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDesktopServices>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMainWindow>
#include <QNetworkReply>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>
#include <QVersionNumber>
#include <memory>

namespace dscale {
namespace {
const QString releases = QStringLiteral("https://github.com/vnschneider/dscale/releases");
}

UpdateNotice::UpdateNotice(QMainWindow *window, QUrl releaseEndpoint)
    : QObject(window),
      releaseEndpoint_(releaseEndpoint.isEmpty()
          ? QUrl(QStringLiteral("https://api.github.com/repos/vnschneider/dscale/releases/latest"))
          : releaseEndpoint),
      executablePath_(QCoreApplication::applicationFilePath()),
      installation_(QStringLiteral("/var/lib/dpkg")) {
    auto *content = window->takeCentralWidget();
    auto *container = new QWidget(window);
    auto *layout = new QVBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    banner_ = new QWidget(container);
    auto *row = new QHBoxLayout(banner_);
    row->setContentsMargins(24, 8, 24, 8);
    message_ = new QLabel(banner_);
    message_->setWordWrap(true);
    updateButton_ = new QPushButton(tr("Atualizar agora"), banner_);
    notesButton_ = new QPushButton(tr("Ver changelog"), banner_);
    row->addWidget(message_, 1);
    row->addWidget(notesButton_);
    row->addWidget(updateButton_);
    layout->addWidget(banner_);
    layout->addWidget(content, 1);
    window->setCentralWidget(container);
    banner_->hide();
    connect(notesButton_, &QPushButton::clicked, this, [this] { QDesktopServices::openUrl(notes_); });
    connect(updateButton_, &QPushButton::clicked, this, [this] {
        if (restartReady_) Q_EMIT restartRequested();
        else update();
    });
    connect(&installation_, &InstalledUpdate::installed, this, [this] {
        restartReady_ = true;
        Q_EMIT restartRequested();
    });
    connect(&automaticTimer_, &QTimer::timeout, this, [this] { check(false); });
}

void UpdateNotice::setAutomaticChecks(bool enabled) {
    if (enabled == automaticTimer_.isActive()) return;
    if (!enabled) {
        automaticTimer_.stop();
        return;
    }
    automaticTimer_.start(std::chrono::hours(12));
    QTimer::singleShot(1500, this, [this] {
        if (automaticTimer_.isActive()) check(false);
    });
}

void UpdateNotice::checkNow() { check(true); }

void UpdateNotice::finishCheck(const QString &status) {
    checking_ = false;
    checkStatus_ = status;
    Q_EMIT checkStatusChanged();
}

void UpdateNotice::check(bool manual) {
    if (restartReady_) {
        finishCheck(tr("A atualização está instalada. Reinicie o DScale para usar a nova versão."));
        return;
    }
    if (checking_) return;
    checking_ = true;
    checkStatus_ = tr("Procurando atualizações…");
    Q_EMIT checkStatusChanged();
    QNetworkRequest request(releaseEndpoint_);
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setTransferTimeout(10000);
    auto *reply = network_.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, manual] {
        reply->deleteLater();
        if (!manual && !automaticTimer_.isActive()) {
            finishCheck({});
            return;
        }
        if (reply->error() != QNetworkReply::NoError) {
            finishCheck(tr("Não foi possível consultar o GitHub. Tente novamente."));
            return;
        }
        const auto data = QJsonDocument::fromJson(reply->readAll()).object();
        const QString tag = data.value("tag_name").toString();
        static const QRegularExpression stable(QStringLiteral("^v?([0-9]+\\.[0-9]+\\.[0-9]+)$"));
        const QString version = stable.match(tag).captured(1);
        if (version.isEmpty() || data.value("draft").toBool() || data.value("prerelease").toBool()) {
            finishCheck(tr("Não foi possível confirmar a versão estável publicada."));
            return;
        }
        if (QVersionNumber::fromString(version) <= QVersionNumber::fromString(QCoreApplication::applicationVersion())) {
            banner_->hide();
            finishCheck(tr("O DScale está atualizado."));
            return;
        }

        notes_ = QUrl(releases + "/tag/" + tag);
        if (updateButton_->isEnabled()) {
            package_.clear();
            digest_.clear();
            packageVersion_.clear();
#if defined(Q_PROCESSOR_X86_64)
            const QRegularExpression file(QStringLiteral("^dscale_%1(?:-[0-9]+)?_amd64\\.deb$")
                                              .arg(QRegularExpression::escape(version)));
            for (const auto &value : data.value("assets").toArray()) {
                const auto asset = value.toObject();
                const QString name = asset.value("name").toString();
                if (!file.match(name).hasMatch()) continue;
                packageName_ = name;
                packageVersion_ = name.section(QLatin1Char('_'), 1, 1);
                package_ = QUrl(releases + "/download/" + tag + "/" + name);
                static const QRegularExpression sha256(QStringLiteral("^sha256:([0-9a-f]{64})$"));
                digest_ = QByteArray::fromHex(sha256.match(asset.value("digest").toString()).captured(1).toLatin1());
                break;
            }
#endif
            message_->setText(tr("DScale %1 disponível · instalada: %2")
                                  .arg(version, QCoreApplication::applicationVersion()));
        }
        banner_->show();
        finishCheck(tr("DScale %1 disponível. Confira o aviso na janela principal.").arg(version));
        if (!manual && releaseEndpoint_.scheme() == QStringLiteral("https")) notify(version);
    });
}

void UpdateNotice::notify(const QString &version) {
    const QString key = QStringLiteral("updates/lastNotifiedVersion");
    if (QSettings().value(key).toString() == version) return;
    auto message = QDBusMessage::createMethodCall("org.freedesktop.Notifications",
        "/org/freedesktop/Notifications", "org.freedesktop.Notifications", "Notify");
    message << QStringLiteral("DScale") << uint(0) << QStringLiteral("io.github.vnschneider.dscale")
            << tr("Nova versão do DScale: %1").arg(version)
            << tr("Abra o DScale para atualizar ou consultar o changelog.")
            << QStringList{} << QVariantMap{} << int(-1);
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [watcher, version, key] {
        const QDBusPendingReply<uint> result = *watcher;
        if (!result.isError()) QSettings().setValue(key, version);
        watcher->deleteLater();
    });
}

void UpdateNotice::update() {
    const QString installer = QStandardPaths::findExecutable(QStringLiteral("deepin-deb-installer"));
    if (installer.isEmpty() || digest_.isEmpty()) {
        if (QDesktopServices::openUrl(package_.isEmpty() ? notes_ : package_)) {
            watchInstallation();
            message_->setText(tr("Abra o pacote oficial baixado no instalador de aplicativos."));
        } else {
            message_->setText(tr("Não foi possível abrir o navegador. Consulte as versões no GitHub."));
        }
        return;
    }
    updateButton_->setEnabled(false);
    message_->setText(tr("Baixando o pacote para abrir no instalador do Deepin…"));
    QNetworkRequest request(package_);
    request.setTransferTimeout(15000);
    auto *reply = network_.get(request);
    constexpr qint64 maximumBytes = 32 * 1024 * 1024;
    connect(reply, &QNetworkReply::downloadProgress, reply, [reply](qint64 received, qint64 total) {
        if (received > maximumBytes || total > maximumBytes) reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, installer] {
        reply->deleteLater();
        updateButton_->setEnabled(true);
        const auto bytes = reply->readAll();
        if (reply->error() != QNetworkReply::NoError || bytes.size() > maximumBytes ||
            QCryptographicHash::hash(bytes, QCryptographicHash::Sha256) != digest_) {
            message_->setText(tr("Não foi possível verificar o pacote. Tente novamente ou consulte o changelog."));
            return;
        }
        auto directory = std::make_shared<QTemporaryDir>();
        const QString path = directory->filePath(packageName_);
        QSaveFile file(path);
        if (!directory->isValid() || !file.open(QIODevice::WriteOnly) ||
            file.write(bytes) != bytes.size() || !file.commit()) {
            message_->setText(tr("Não foi possível salvar o pacote baixado."));
            return;
        }
        // The installer may forward the file to an existing GUI and exit immediately.
        // Keep the verified package available for the duration of this app session.
        connect(this, &QObject::destroyed, [directory] {});
        if (QProcess::startDetached(installer, {path})) {
            message_->setText(watchInstallation()
                ? tr("Confirme a atualização no instalador do Deepin. O DScale reiniciará após a instalação.")
                : tr("Confirme a atualização no instalador do Deepin. Depois, reabra o DScale."));
        } else {
            message_->setText(tr("Não foi possível abrir o instalador do Deepin."));
        }
    });
}

bool UpdateNotice::watchInstallation() {
    return executablePath_ == QStringLiteral("/usr/bin/dscale") && installation_.watchVersion(packageVersion_);
}

void UpdateNotice::deferRestart() {
    message_->setText(tr("Atualização instalada. Termine a edição atual e reinicie o DScale."));
    updateButton_->setText(tr("Reiniciar agora"));
    updateButton_->setEnabled(true);
    banner_->show();
}
} // namespace dscale
