#pragma once

#include "core/Types.h"
#include <QMap>
#include <QString>
#include <vector>

namespace dscale {

enum class ProfileTargetRole {
    SpecificMonitor, // Matched via persistentMonitorId (+ optional preferredConnector)
    InternalPanel,   // Generic template: eDP / LVDS / DSI
    ExternalDisplay, // Generic template: HDMI / DP / VGA / USB-C
    AllActiveOutputs // Generic template: every active non-mirrored monitor
};

struct ProfileMonitorEntry {
    ProfileTargetRole role{ProfileTargetRole::SpecificMonitor};
    QString persistentMonitorId;
    QString preferredConnector;
    QString displayLabel;
    int scalePercent{100};

    QJsonObject toJson() const;
    static ProfileMonitorEntry fromJson(const QJsonObject &obj, bool *validOut = nullptr);
};

struct ScaleProfile {
    QString id;
    QString name;
    bool builtInSuggested{false};
    bool autoApplyOnMatchingTopology{false};
    QString associatedTopologySignature;
    std::vector<ProfileMonitorEntry> entries;

    QJsonObject toJson() const;
    static ScaleProfile fromJson(const QJsonObject &obj, bool *validOut = nullptr);
};

struct ProfileResolution {
    ResultStatus status;
    QMap<QString, int> targetScalesByOutputName;
    QStringList missingMonitors;
    QStringList ambiguousMonitors;
    QStringList notes;
    bool topologyDiffers{false};
    bool requiresConfirmationPrompt{false};
};

struct LegacyPocInspection {
    bool found{false};
    bool valid{false};
    QString filePath;
    QMap<QString, int> connectorScales;
    QString summary;
};

class ProfileManager {
public:
    explicit ProfileManager(const QString &configDirOverride = QString());

    QString profilesFilePath() const;

    ResultStatus load();
    ResultStatus save() const;

    const std::vector<ScaleProfile> &profiles() const { return profiles_; }
    const ScaleProfile *findById(const QString &id) const;
    const ScaleProfile *findByName(const QString &name) const;
    const ScaleProfile *findAutoProfileForTopology(const DisplaySnapshot &snapshot) const;

    ResultStatus upsertProfile(ScaleProfile profile, QString *assignedIdOut = nullptr);
    ResultStatus renameProfile(const QString &id, const QString &newName);
    ResultStatus duplicateProfile(const QString &id, QString *newIdOut = nullptr);
    ResultStatus removeProfile(const QString &id);

    ScaleProfile buildProfileFromSnapshot(const QString &name,
                                          const DisplaySnapshot &snapshot,
                                          bool associateTopology = true) const;

    ProfileResolution resolveForSnapshot(const ScaleProfile &profile,
                                         const DisplaySnapshot &snapshot) const;

    ResultStatus exportProfileToFile(const QString &id, const QString &filePath) const;
    ResultStatus importProfileFromFile(const QString &filePath, QString *importedIdOut = nullptr);
    static ResultStatus validateImportedProfileJson(const QByteArray &jsonBytes,
                                                    ScaleProfile *parsedOut);

    // Non-destructive read-only inspection and explicit opt-in import of the legacy Python/Tkinter PoC
    static LegacyPocInspection inspectLegacyPoc(const QString &pocJsonPath = QString());
    ResultStatus importLegacyPocProfile(const DisplaySnapshot &currentSnapshot,
                                        const QString &pocJsonPath = QString(),
                                        QString *importedIdOut = nullptr);

    bool recoveredFromCorruption() const { return recoveredFromCorruption_; }

    static std::vector<ScaleProfile> defaultSuggestedProfiles();

private:
    void ensureSuggestedProfilesPresent();

    QString configDir_;
    std::vector<ScaleProfile> profiles_;
    bool recoveredFromCorruption_{false};
};

} // namespace dscale
