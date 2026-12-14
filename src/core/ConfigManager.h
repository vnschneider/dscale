#pragma once

#include "core/Types.h"
#include <QMap>
#include <QString>

namespace dscale {

struct AppSettings {
    int schemaVersion{1};
    bool startWithSession{false};
    bool startMinimized{false};
    bool globalShortcutEnabled{false};
    bool autoCheckUpdates{true};
    bool closeToTray{true};
    bool restoreLastConfirmedOnStartup{false};
    bool autoApplyProfilesOnHotplug{false};
    bool promptOnNewTopology{true};
    bool automationPaused{false};
    QString lastConfirmedProfileId;
    QString lastConfirmedTopologySignature;
    QMap<QString, int> lastConfirmedMonitorScales; // persistentMonitorId -> confirmed %

    QJsonObject toJson() const;
    static AppSettings fromJson(const QJsonObject &obj, bool *validOut = nullptr);
};

class ConfigManager {
public:
    explicit ConfigManager(const QString &configDirOverride = QString(),
                           const QString &autostartDirOverride = QString());

    QString configDir() const { return configDir_; }
    QString settingsFilePath() const;
    QString autostartDesktopFilePath() const;

    ResultStatus load();
    ResultStatus save(const AppSettings &newSettings);

    const AppSettings &settings() const { return settings_; }
    bool recoveredFromCorruption() const { return recoveredFromCorruption_; }
    QString recoveryMessage() const { return recoveryMessage_; }

    // Records confirmed display state (ONLY called after user/watchdog confirmation!)
    ResultStatus recordConfirmedState(const DisplaySnapshot &confirmedSnapshot,
                                      const QString &appliedProfileId = QString());

    ResultStatus syncAutostartDesktopFile(const QString &executablePath = QString());
    bool isAutostartDesktopFilePresent() const;

    static QString defaultConfigDir();
    static QString defaultDataDir();
    static QString defaultAutostartDir();

private:
    QString configDir_;
    QString autostartDir_;
    AppSettings settings_;
    bool recoveredFromCorruption_{false};
    QString recoveryMessage_;
};

} // namespace dscale
