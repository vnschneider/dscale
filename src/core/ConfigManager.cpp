#include "core/ConfigManager.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>

namespace dscale {

QJsonObject AppSettings::toJson() const {
    QJsonObject obj;
    obj[QStringLiteral("schemaVersion")] = 1;
    obj[QStringLiteral("startWithSession")] = startWithSession;
    obj[QStringLiteral("startMinimized")] = startMinimized;
    obj[QStringLiteral("globalShortcutEnabled")] = globalShortcutEnabled;
    obj[QStringLiteral("autoCheckUpdates")] = autoCheckUpdates;
    obj[QStringLiteral("closeToTray")] = closeToTray;
    obj[QStringLiteral("restoreLastConfirmedOnStartup")] = restoreLastConfirmedOnStartup;
    obj[QStringLiteral("autoApplyProfilesOnHotplug")] = autoApplyProfilesOnHotplug;
    obj[QStringLiteral("promptOnNewTopology")] = promptOnNewTopology;
    obj[QStringLiteral("automationPaused")] = automationPaused;
    obj[QStringLiteral("lastConfirmedProfileId")] = lastConfirmedProfileId;
    obj[QStringLiteral("lastConfirmedTopologySignature")] = lastConfirmedTopologySignature;

    QJsonObject monMap;
    for (auto it = lastConfirmedMonitorScales.cbegin(); it != lastConfirmedMonitorScales.cend(); ++it) {
        monMap[it.key()] = it.value();
    }
    obj[QStringLiteral("lastConfirmedMonitorScales")] = monMap;
    return obj;
}

AppSettings AppSettings::fromJson(const QJsonObject &obj, bool *validOut) {
    AppSettings s;
    if (!obj.contains(QStringLiteral("schemaVersion")) ||
        !obj[QStringLiteral("schemaVersion")].isDouble()) {
        if (validOut) *validOut = false;
        return s;
    }
    const int ver = obj[QStringLiteral("schemaVersion")].toInt();
    if (ver < 1 || ver > 1) {
        if (validOut) *validOut = false;
        return s;
    }

    s.schemaVersion = 1;
    s.startWithSession = obj[QStringLiteral("startWithSession")].toBool(false);
    s.startMinimized = obj[QStringLiteral("startMinimized")].toBool(false);
    s.globalShortcutEnabled = obj[QStringLiteral("globalShortcutEnabled")].toBool(false);
    s.autoCheckUpdates = obj[QStringLiteral("autoCheckUpdates")].toBool(true);
    s.closeToTray = obj[QStringLiteral("closeToTray")].toBool(true);
    s.restoreLastConfirmedOnStartup =
        obj[QStringLiteral("restoreLastConfirmedOnStartup")].toBool(false);
    s.autoApplyProfilesOnHotplug =
        obj[QStringLiteral("autoApplyProfilesOnHotplug")].toBool(false);
    s.promptOnNewTopology = obj[QStringLiteral("promptOnNewTopology")].toBool(true);
    s.automationPaused = obj[QStringLiteral("automationPaused")].toBool(false);
    s.lastConfirmedProfileId = obj[QStringLiteral("lastConfirmedProfileId")].toString();
    s.lastConfirmedTopologySignature =
        obj[QStringLiteral("lastConfirmedTopologySignature")].toString();

    const QJsonObject monObj = obj[QStringLiteral("lastConfirmedMonitorScales")].toObject();
    for (auto it = monObj.begin(); it != monObj.end(); ++it) {
        if (it.value().isDouble()) {
            const int pct = it.value().toInt();
            if (pct >= kMinScalePercent && pct <= kMaxScalePercent && it.key().size() <= 128) {
                s.lastConfirmedMonitorScales[it.key()] = pct;
            }
        }
    }

    if (validOut) *validOut = true;
    return s;
}

ConfigManager::ConfigManager(const QString &configDirOverride, const QString &autostartDirOverride)
    : configDir_(configDirOverride.isEmpty() ? defaultConfigDir() : configDirOverride),
      autostartDir_(autostartDirOverride.isEmpty() ? defaultAutostartDir() : autostartDirOverride) {}

QString ConfigManager::defaultConfigDir() {
    QString base = qEnvironmentVariable("XDG_CONFIG_HOME");
    if (base.isEmpty()) {
        base = QDir::homePath() + QStringLiteral("/.config");
    }
    return base + QStringLiteral("/dscale");
}

QString ConfigManager::defaultDataDir() {
    QString base = qEnvironmentVariable("XDG_DATA_HOME");
    if (base.isEmpty()) {
        base = QDir::homePath() + QStringLiteral("/.local/share");
    }
    return base + QStringLiteral("/dscale");
}

QString ConfigManager::defaultAutostartDir() {
    QString base = qEnvironmentVariable("XDG_CONFIG_HOME");
    if (base.isEmpty()) {
        base = QDir::homePath() + QStringLiteral("/.config");
    }
    return base + QStringLiteral("/autostart");
}

QString ConfigManager::settingsFilePath() const {
    return configDir_ + QStringLiteral("/settings.json");
}

QString ConfigManager::autostartDesktopFilePath() const {
    return autostartDir_ + QStringLiteral("/io.github.vnschneider.dscale.desktop");
}

ResultStatus ConfigManager::load() {
    recoveredFromCorruption_ = false;
    recoveryMessage_.clear();

    const QString path = settingsFilePath();
    if (!QFile::exists(path)) {
        settings_ = AppSettings{};
        settings_.startWithSession = isAutostartDesktopFilePresent();
        return ResultStatus::success();
    }

    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        return ResultStatus::failure(
            ErrorCode::StorageError,
            QCoreApplication::translate("ConfigManager",
                                        "Não foi possível abrir '%1' para leitura.")
                .arg(path));
    }

    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    f.close();

    bool valid = false;
    if (err.error == QJsonParseError::NoError && doc.isObject()) {
        settings_ = AppSettings::fromJson(doc.object(), &valid);
    }

    if (!valid) {
        const QString backupPath =
            path + QStringLiteral(".corrupt.%1.bak").arg(QDateTime::currentSecsSinceEpoch());
        QFile::rename(path, backupPath);
        settings_ = AppSettings{};
        recoveredFromCorruption_ = true;
        recoveryMessage_ = QCoreApplication::translate(
            "ConfigManager",
            "Arquivo de configuração inválido detectado. Backup salvo em '%1' e padrões seguros restaurados.")
            .arg(backupPath);
        save(settings_);
    }

    return ResultStatus::success();
}

ResultStatus ConfigManager::save(const AppSettings &newSettings) {
    QDir().mkpath(configDir_);
    QSaveFile sf(settingsFilePath());
    if (!sf.open(QIODevice::WriteOnly)) {
        return ResultStatus::failure(
            ErrorCode::StorageError,
            QCoreApplication::translate("ConfigManager",
                                        "Falha ao gravar configurações em '%1'.")
                .arg(settingsFilePath()));
    }
    sf.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    sf.write(QJsonDocument(newSettings.toJson()).toJson(QJsonDocument::Indented));
    if (!sf.commit()) {
        return ResultStatus::failure(
            ErrorCode::StorageError,
            QCoreApplication::translate("ConfigManager",
                                        "Falha no commit atômico de '%1'.")
                .arg(settingsFilePath()));
    }
    settings_ = newSettings;
    return syncAutostartDesktopFile();
}

ResultStatus ConfigManager::recordConfirmedState(const DisplaySnapshot &confirmedSnapshot,
                                                 const QString &appliedProfileId) {
    AppSettings updated = settings_;
    if (!appliedProfileId.isEmpty()) {
        updated.lastConfirmedProfileId = appliedProfileId;
    }
    updated.lastConfirmedTopologySignature = confirmedSnapshot.topologySignature();

    for (const auto &o : confirmedSnapshot.activeOutputs()) {
        if (!o.persistentMonitorId.isEmpty() && !o.duplicateEdidAmbiguous &&
            o.scaleInfo.kind == ScaleKind::UniformPercent &&
            o.scaleInfo.scalePercent >= kMinScalePercent &&
            o.scaleInfo.scalePercent <= kMaxScalePercent) {
            updated.lastConfirmedMonitorScales[o.persistentMonitorId] = o.scaleInfo.scalePercent;
        }
    }
    return save(updated);
}

bool ConfigManager::isAutostartDesktopFilePresent() const {
    return QFile::exists(autostartDesktopFilePath());
}

ResultStatus ConfigManager::syncAutostartDesktopFile(const QString &executablePath) {
    const QString desktopPath = autostartDesktopFilePath();
    if (!settings_.startWithSession) {
        if (QFile::exists(desktopPath)) {
            QFile::remove(desktopPath);
        }
        return ResultStatus::success();
    }

    QDir().mkpath(autostartDir_);
    QString exe = executablePath;
    if (exe.isEmpty()) {
        exe = QCoreApplication::applicationFilePath();
        if (exe.isEmpty() || exe.contains(QStringLiteral("test_"))) {
            exe = QStringLiteral("dscale");
        }
    }

    // Quote executable path safely per Desktop Entry Spec if it contains spaces
    const QString execField = exe.contains(QLatin1Char(' '))
                                  ? QStringLiteral("\"%1\" --autostart").arg(exe)
                                  : QStringLiteral("%1 --autostart").arg(exe);

    const QString content = QStringLiteral(
        "[Desktop Entry]\n"
        "Type=Application\n"
        "Version=1.0\n"
        "Name=DScale\n"
        "GenericName=Escala de Monitores X11\n"
        "GenericName[pt_BR]=Escala de Monitores X11\n"
        "Comment=Suas telas. Sua escala.\n"
        "Comment[pt_BR]=Gerenciador de escalas por monitor para X11 no Deepin\n"
        "Icon=io.github.vnschneider.dscale\n"
        "Exec=%1\n"
        "Terminal=false\n"
        "Categories=Settings;HardwareSettings;Qt;\n"
        "StartupNotify=false\n"
        "X-GNOME-Autostart-enabled=true\n"
        "X-Deepin-CreatedBy=DScale\n")
                                .arg(execField);

    QSaveFile sf(desktopPath);
    if (!sf.open(QIODevice::WriteOnly)) {
        return ResultStatus::failure(
            ErrorCode::StorageError,
            QCoreApplication::translate("ConfigManager",
                                        "Falha ao gravar autostart XDG em '%1'.")
                .arg(desktopPath));
    }
    sf.write(content.toUtf8());
    if (!sf.commit()) {
        return ResultStatus::failure(
            ErrorCode::StorageError,
            QCoreApplication::translate("ConfigManager",
                                        "Falha ao finalizar autostart XDG em '%1'.")
                .arg(desktopPath));
    }
    return ResultStatus::success();
}

} // namespace dscale
