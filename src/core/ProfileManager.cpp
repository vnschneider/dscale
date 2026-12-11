#include "core/ProfileManager.h"

#include "core/ConfigManager.h"
#include "core/MonitorManager.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QSet>
#include <QUuid>

namespace dscale {

namespace {

bool isSafeDisplayText(const QString &s, int maxLen = 128) {
    if (s.isEmpty() || s.size() > maxLen) {
        return false;
    }
    for (const QChar ch : s) {
        if (ch.unicode() < 0x20 && ch != QLatin1Char('\t')) {
            return false;
        }
    }
    return true;
}

bool isInternalConnectorName(const QString &name) {
    return name.startsWith(QStringLiteral("eDP"), Qt::CaseInsensitive) ||
           name.startsWith(QStringLiteral("LVDS"), Qt::CaseInsensitive) ||
           name.startsWith(QStringLiteral("DSI"), Qt::CaseInsensitive);
}

QString roleToString(ProfileTargetRole role) {
    switch (role) {
    case ProfileTargetRole::SpecificMonitor:
        return QStringLiteral("specific");
    case ProfileTargetRole::InternalPanel:
        return QStringLiteral("internal");
    case ProfileTargetRole::ExternalDisplay:
        return QStringLiteral("external");
    case ProfileTargetRole::AllActiveOutputs:
        return QStringLiteral("all");
    }
    return QStringLiteral("specific");
}

bool stringToRole(const QString &s, ProfileTargetRole *out) {
    if (s == QStringLiteral("specific")) {
        *out = ProfileTargetRole::SpecificMonitor;
        return true;
    }
    if (s == QStringLiteral("internal")) {
        *out = ProfileTargetRole::InternalPanel;
        return true;
    }
    if (s == QStringLiteral("external")) {
        *out = ProfileTargetRole::ExternalDisplay;
        return true;
    }
    if (s == QStringLiteral("all")) {
        *out = ProfileTargetRole::AllActiveOutputs;
        return true;
    }
    return false;
}

} // namespace

QJsonObject ProfileMonitorEntry::toJson() const {
    QJsonObject obj;
    obj[QStringLiteral("role")] = roleToString(role);
    obj[QStringLiteral("persistentMonitorId")] = persistentMonitorId;
    obj[QStringLiteral("preferredConnector")] = preferredConnector;
    obj[QStringLiteral("displayLabel")] = displayLabel;
    obj[QStringLiteral("scalePercent")] = scalePercent;
    return obj;
}

ProfileMonitorEntry ProfileMonitorEntry::fromJson(const QJsonObject &obj, bool *validOut) {
    ProfileMonitorEntry e;
    // Reject unknown/suspicious executable keys
    static const QSet<QString> kAllowedKeys = {
        QStringLiteral("role"),
        QStringLiteral("persistentMonitorId"),
        QStringLiteral("preferredConnector"),
        QStringLiteral("displayLabel"),
        QStringLiteral("scalePercent"),
    };
    for (auto it = obj.begin(); it != obj.end(); ++it) {
        if (!kAllowedKeys.contains(it.key())) {
            if (validOut) *validOut = false;
            return e;
        }
    }

    if (!stringToRole(obj[QStringLiteral("role")].toString(QStringLiteral("specific")), &e.role)) {
        if (validOut) *validOut = false;
        return e;
    }
    if (!obj[QStringLiteral("scalePercent")].isDouble()) {
        if (validOut) *validOut = false;
        return e;
    }
    e.scalePercent = obj[QStringLiteral("scalePercent")].toInt();
    if (e.scalePercent < kMinScalePercent || e.scalePercent > kMaxScalePercent) {
        if (validOut) *validOut = false;
        return e;
    }

    e.persistentMonitorId = obj[QStringLiteral("persistentMonitorId")].toString();
    e.preferredConnector = obj[QStringLiteral("preferredConnector")].toString();
    e.displayLabel = obj[QStringLiteral("displayLabel")].toString();

    if (e.persistentMonitorId.size() > 128 || e.preferredConnector.size() > 64 ||
        e.displayLabel.size() > 128) {
        if (validOut) *validOut = false;
        return e;
    }
    if (e.role == ProfileTargetRole::SpecificMonitor && e.persistentMonitorId.isEmpty()) {
        if (validOut) *validOut = false;
        return e;
    }

    if (validOut) *validOut = true;
    return e;
}

QJsonObject ScaleProfile::toJson() const {
    QJsonObject obj;
    obj[QStringLiteral("id")] = id;
    obj[QStringLiteral("name")] = name;
    obj[QStringLiteral("builtInSuggested")] = builtInSuggested;
    obj[QStringLiteral("autoApplyOnMatchingTopology")] = autoApplyOnMatchingTopology;
    obj[QStringLiteral("associatedTopologySignature")] = associatedTopologySignature;

    QJsonArray arr;
    for (const auto &e : entries) {
        arr.append(e.toJson());
    }
    obj[QStringLiteral("entries")] = arr;
    return obj;
}

ScaleProfile ScaleProfile::fromJson(const QJsonObject &obj, bool *validOut) {
    ScaleProfile p;
    static const QSet<QString> kAllowedKeys = {
        QStringLiteral("schemaVersion"),
        QStringLiteral("id"),
        QStringLiteral("name"),
        QStringLiteral("builtInSuggested"),
        QStringLiteral("autoApplyOnMatchingTopology"),
        QStringLiteral("associatedTopologySignature"),
        QStringLiteral("entries"),
    };
    for (auto it = obj.begin(); it != obj.end(); ++it) {
        if (!kAllowedKeys.contains(it.key())) {
            if (validOut) *validOut = false;
            return p;
        }
    }

    p.id = obj[QStringLiteral("id")].toString().trimmed();
    p.name = obj[QStringLiteral("name")].toString().trimmed();
    if (!isSafeDisplayText(p.name, 80) || p.id.size() > 80) {
        if (validOut) *validOut = false;
        return p;
    }
    if (p.id.isEmpty()) {
        p.id = QUuid::createUuid().toString(QUuid::Id128);
    }

    p.builtInSuggested = obj[QStringLiteral("builtInSuggested")].toBool(false);
    p.autoApplyOnMatchingTopology = obj[QStringLiteral("autoApplyOnMatchingTopology")].toBool(false);
    p.associatedTopologySignature = obj[QStringLiteral("associatedTopologySignature")].toString();
    if (p.associatedTopologySignature.size() > 512) {
        if (validOut) *validOut = false;
        return p;
    }

    const QJsonArray arr = obj[QStringLiteral("entries")].toArray();
    if (arr.isEmpty() || arr.size() > 32) {
        if (validOut) *validOut = false;
        return p;
    }

    for (const auto &v : arr) {
        if (!v.isObject()) {
            if (validOut) *validOut = false;
            return p;
        }
        bool entryOk = false;
        ProfileMonitorEntry entry = ProfileMonitorEntry::fromJson(v.toObject(), &entryOk);
        if (!entryOk) {
            if (validOut) *validOut = false;
            return p;
        }
        p.entries.push_back(std::move(entry));
    }

    if (validOut) *validOut = true;
    return p;
}

ProfileManager::ProfileManager(const QString &configDirOverride)
    : configDir_(configDirOverride.isEmpty() ? ConfigManager::defaultConfigDir()
                                             : configDirOverride) {}

QString ProfileManager::profilesFilePath() const {
    return configDir_ + QStringLiteral("/profiles.json");
}

std::vector<ScaleProfile> ProfileManager::defaultSuggestedProfiles() {
    std::vector<ScaleProfile> list;

    {
        ScaleProfile p;
        p.id = QStringLiteral("builtin-workstation");
        p.name = QStringLiteral("Estação de trabalho");
        p.builtInSuggested = true;
        p.autoApplyOnMatchingTopology = false;
        p.entries = {
            {ProfileTargetRole::ExternalDisplay, {}, {}, QStringLiteral("Monitor externo"), 90},
            {ProfileTargetRole::InternalPanel, {}, {}, QStringLiteral("Tela integrada"), 115},
        };
        list.push_back(std::move(p));
    }
    {
        ScaleProfile p;
        p.id = QStringLiteral("builtin-reading");
        p.name = QStringLiteral("Leitura");
        p.builtInSuggested = true;
        p.autoApplyOnMatchingTopology = false;
        p.entries = {
            {ProfileTargetRole::ExternalDisplay, {}, {}, QStringLiteral("Monitor externo"), 100},
            {ProfileTargetRole::InternalPanel, {}, {}, QStringLiteral("Tela integrada"), 125},
        };
        list.push_back(std::move(p));
    }
    {
        ScaleProfile p;
        p.id = QStringLiteral("builtin-gaming");
        p.name = QStringLiteral("Jogos");
        p.builtInSuggested = true;
        p.autoApplyOnMatchingTopology = false;
        p.entries = {
            {ProfileTargetRole::AllActiveOutputs, {}, {}, QStringLiteral("Todos os monitores"), 100},
        };
        list.push_back(std::move(p));
    }
    {
        ScaleProfile p;
        p.id = QStringLiteral("builtin-mobile");
        p.name = QStringLiteral("Notebook móvel");
        p.builtInSuggested = true;
        p.autoApplyOnMatchingTopology = false;
        p.entries = {
            {ProfileTargetRole::InternalPanel, {}, {}, QStringLiteral("Tela integrada"), 115},
        };
        list.push_back(std::move(p));
    }

    return list;
}

void ProfileManager::ensureSuggestedProfilesPresent() {
    const auto defaults = defaultSuggestedProfiles();
    for (const auto &def : defaults) {
        if (!findById(def.id)) {
            profiles_.push_back(def);
        }
    }
}

ResultStatus ProfileManager::load() {
    recoveredFromCorruption_ = false;
    profiles_.clear();

    const QString path = profilesFilePath();
    if (!QFile::exists(path)) {
        profiles_ = defaultSuggestedProfiles();
        return ResultStatus::success();
    }

    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        return ResultStatus::failure(
            ErrorCode::StorageError,
            QCoreApplication::translate("ProfileManager", "Falha ao abrir '%1'.").arg(path));
    }

    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    f.close();

    bool ok = false;
    if (err.error == QJsonParseError::NoError && doc.isObject()) {
        const QJsonObject root = doc.object();
        if (root[QStringLiteral("schemaVersion")].toInt() == 1 &&
            root[QStringLiteral("profiles")].isArray()) {
            ok = true;
            for (const auto &v : root[QStringLiteral("profiles")].toArray()) {
                bool pOk = false;
                ScaleProfile p = ScaleProfile::fromJson(v.toObject(), &pOk);
                if (!pOk) {
                    ok = false;
                    break;
                }
                profiles_.push_back(std::move(p));
            }
        }
    }

    if (!ok) {
        const QString backupPath =
            path + QStringLiteral(".corrupt.%1.bak").arg(QDateTime::currentSecsSinceEpoch());
        QFile::rename(path, backupPath);
        recoveredFromCorruption_ = true;
        profiles_ = defaultSuggestedProfiles();
        save();
        return ResultStatus::success();
    }

    if (profiles_.empty()) {
        ensureSuggestedProfilesPresent();
    }
    return ResultStatus::success();
}

ResultStatus ProfileManager::save() const {
    QDir().mkpath(configDir_);
    QSaveFile sf(profilesFilePath());
    if (!sf.open(QIODevice::WriteOnly)) {
        return ResultStatus::failure(
            ErrorCode::StorageError,
            QCoreApplication::translate("ProfileManager",
                                        "Falha ao gravar perfis em '%1'.")
                .arg(profilesFilePath()));
    }
    sf.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);

    QJsonObject root;
    root[QStringLiteral("schemaVersion")] = 1;
    QJsonArray arr;
    for (const auto &p : profiles_) {
        arr.append(p.toJson());
    }
    root[QStringLiteral("profiles")] = arr;

    sf.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    if (!sf.commit()) {
        return ResultStatus::failure(
            ErrorCode::StorageError,
            QCoreApplication::translate("ProfileManager",
                                        "Falha no commit atômico de perfis."));
    }
    return ResultStatus::success();
}

const ScaleProfile *ProfileManager::findById(const QString &id) const {
    for (const auto &p : profiles_) {
        if (p.id == id) {
            return &p;
        }
    }
    return nullptr;
}

const ScaleProfile *ProfileManager::findByName(const QString &name) const {
    for (const auto &p : profiles_) {
        if (p.name.compare(name.trimmed(), Qt::CaseInsensitive) == 0) {
            return &p;
        }
    }
    return nullptr;
}

const ScaleProfile *ProfileManager::findAutoProfileForTopology(const DisplaySnapshot &snapshot) const {
    const QString sig = snapshot.topologySignature();
    if (sig.isEmpty()) {
        return nullptr;
    }
    for (const auto &p : profiles_) {
        if (p.autoApplyOnMatchingTopology && p.associatedTopologySignature == sig) {
            return &p;
        }
    }
    return nullptr;
}

ResultStatus ProfileManager::upsertProfile(ScaleProfile profile, QString *assignedIdOut) {
    profile.name = profile.name.trimmed();
    if (!isSafeDisplayText(profile.name, 80) || profile.entries.empty()) {
        return ResultStatus::failure(
            ErrorCode::InvalidProfileSchema,
            QCoreApplication::translate("ProfileManager",
                                        "Nome de perfil inválido ou lista de monitores vazia."));
    }
    for (const auto &e : profile.entries) {
        if (e.scalePercent < kMinScalePercent || e.scalePercent > kMaxScalePercent) {
            return ResultStatus::failure(
                ErrorCode::ScaleOutOfRange,
                QCoreApplication::translate("ProfileManager",
                                            "Escala fora da faixa permitida (80–200%)."));
        }
    }

    if (profile.id.isEmpty()) {
        profile.id = QUuid::createUuid().toString(QUuid::Id128);
    }

    // If autoApplyOnMatchingTopology is enabled on this profile, disable it on others sharing the
    // exact same topology signature so there is never ambiguity.
    if (profile.autoApplyOnMatchingTopology && !profile.associatedTopologySignature.isEmpty()) {
        for (auto &existing : profiles_) {
            if (existing.id != profile.id &&
                existing.associatedTopologySignature == profile.associatedTopologySignature) {
                existing.autoApplyOnMatchingTopology = false;
            }
        }
    }

    bool replaced = false;
    for (auto &existing : profiles_) {
        if (existing.id == profile.id) {
            existing = profile;
            replaced = true;
            break;
        }
    }
    if (!replaced) {
        profiles_.push_back(profile);
    }

    if (assignedIdOut) {
        *assignedIdOut = profile.id;
    }
    return save();
}

ResultStatus ProfileManager::renameProfile(const QString &id, const QString &newName) {
    const QString trimmed = newName.trimmed();
    if (!isSafeDisplayText(trimmed, 80)) {
        return ResultStatus::failure(
            ErrorCode::InvalidProfileSchema,
            QCoreApplication::translate("ProfileManager", "Nome de perfil inválido."));
    }
    for (auto &p : profiles_) {
        if (p.id == id) {
            p.name = trimmed;
            return save();
        }
    }
    return ResultStatus::failure(
        ErrorCode::InvalidProfileSchema,
        QCoreApplication::translate("ProfileManager", "Perfil não encontrado."));
}

ResultStatus ProfileManager::duplicateProfile(const QString &id, QString *newIdOut) {
    const ScaleProfile *orig = findById(id);
    if (!orig) {
        return ResultStatus::failure(
            ErrorCode::InvalidProfileSchema,
            QCoreApplication::translate("ProfileManager", "Perfil de origem não encontrado."));
    }
    ScaleProfile copy = *orig;
    copy.id = QUuid::createUuid().toString(QUuid::Id128);
    copy.name = QCoreApplication::translate("ProfileManager", "%1 (Cópia)").arg(orig->name);
    copy.builtInSuggested = false;
    copy.autoApplyOnMatchingTopology = false;
    return upsertProfile(std::move(copy), newIdOut);
}

ResultStatus ProfileManager::removeProfile(const QString &id) {
    const auto it = std::remove_if(profiles_.begin(), profiles_.end(), [&](const ScaleProfile &p) {
        return p.id == id;
    });
    if (it == profiles_.end()) {
        return ResultStatus::failure(
            ErrorCode::InvalidProfileSchema,
            QCoreApplication::translate("ProfileManager", "Perfil não encontrado para exclusão."));
    }
    profiles_.erase(it, profiles_.end());
    return save();
}

ScaleProfile ProfileManager::buildProfileFromSnapshot(const QString &name,
                                                      const DisplaySnapshot &snapshot,
                                                      bool associateTopology) const {
    ScaleProfile p;
    p.id = QUuid::createUuid().toString(QUuid::Id128);
    p.name = name.trimmed();
    p.builtInSuggested = false;
    if (associateTopology) {
        p.associatedTopologySignature = snapshot.topologySignature();
    }

    for (const auto &o : snapshot.activeOutputs()) {
        ProfileMonitorEntry e;
        e.role = ProfileTargetRole::SpecificMonitor;
        e.persistentMonitorId = o.persistentMonitorId;
        e.preferredConnector = o.name;
        e.displayLabel = o.friendlyName();
        e.scalePercent = (o.scaleInfo.kind == ScaleKind::UniformPercent)
                             ? std::clamp(o.scaleInfo.scalePercent, kMinScalePercent, kMaxScalePercent)
                             : 100;
        p.entries.push_back(std::move(e));
    }
    return p;
}

ProfileResolution ProfileManager::resolveForSnapshot(const ScaleProfile &profile,
                                                     const DisplaySnapshot &snapshot) const {
    ProfileResolution res;
    const auto activeOuts = snapshot.activeOutputs();
    if (activeOuts.empty()) {
        res.status = ResultStatus::failure(
            ErrorCode::OutputInactiveOrDisconnected,
            QCoreApplication::translate("ProfileManager", "Nenhum monitor ativo conectado."));
        return res;
    }

    if (!profile.associatedTopologySignature.isEmpty() &&
        profile.associatedTopologySignature != snapshot.topologySignature()) {
        res.topologyDiffers = true;
        res.requiresConfirmationPrompt = true;
        res.notes << QCoreApplication::translate(
            "ProfileManager",
            "A combinação atual de monitores difere da topologia salva no perfil. Apenas os monitores correspondentes serão ajustados, preservando o layout atual.");
    }

    for (const auto &entry : profile.entries) {
        switch (entry.role) {
        case ProfileTargetRole::AllActiveOutputs: {
            for (const auto &o : activeOuts) {
                if (!o.isMirrored && !o.sharesCrtc) {
                    res.targetScalesByOutputName[o.name] = entry.scalePercent;
                }
            }
            break;
        }
        case ProfileTargetRole::InternalPanel: {
            bool matched = false;
            for (const auto &o : activeOuts) {
                if (isInternalConnectorName(o.name) && !o.isMirrored) {
                    res.targetScalesByOutputName[o.name] = entry.scalePercent;
                    matched = true;
                }
            }
            if (!matched) {
                res.missingMonitors << (entry.displayLabel.isEmpty()
                                            ? QCoreApplication::translate("ProfileManager", "Tela integrada")
                                            : entry.displayLabel);
            }
            break;
        }
        case ProfileTargetRole::ExternalDisplay: {
            bool matched = false;
            for (const auto &o : activeOuts) {
                if (!isInternalConnectorName(o.name) && !o.isMirrored) {
                    res.targetScalesByOutputName[o.name] = entry.scalePercent;
                    matched = true;
                }
            }
            if (!matched) {
                res.missingMonitors << (entry.displayLabel.isEmpty()
                                            ? QCoreApplication::translate("ProfileManager", "Monitor externo")
                                            : entry.displayLabel);
            }
            break;
        }
        case ProfileTargetRole::SpecificMonitor: {
            bool ambiguous = false;
            const OutputState *matchedOut = MonitorManager::matchMonitor(
                snapshot, entry.persistentMonitorId, entry.preferredConnector, &ambiguous);
            const QString label =
                entry.displayLabel.isEmpty() ? entry.preferredConnector : entry.displayLabel;
            if (ambiguous) {
                res.ambiguousMonitors << label;
                res.requiresConfirmationPrompt = true;
            } else if (!matchedOut || !matchedOut->active) {
                res.missingMonitors << label;
                res.requiresConfirmationPrompt = true;
            } else {
                res.targetScalesByOutputName[matchedOut->name] = entry.scalePercent;
            }
            break;
        }
        }
    }

    if (res.targetScalesByOutputName.isEmpty()) {
        res.status = ResultStatus::failure(
            ErrorCode::OutputNotFound,
            QCoreApplication::translate(
                "ProfileManager",
                "Nenhum monitor ativo corresponde ao perfil '%1'.").arg(profile.name));
        return res;
    }

    res.status = ResultStatus::success();
    return res;
}

ResultStatus ProfileManager::validateImportedProfileJson(const QByteArray &jsonBytes,
                                                         ScaleProfile *parsedOut) {
    if (jsonBytes.isEmpty() || jsonBytes.size() > 65536) {
        return ResultStatus::failure(
            ErrorCode::InvalidProfileSchema,
            QCoreApplication::translate("ProfileManager",
                                        "Arquivo de perfil vazio ou excede o tamanho máximo permitido (64 KB)."));
    }

    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(jsonBytes, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return ResultStatus::failure(
            ErrorCode::InvalidProfileSchema,
            QCoreApplication::translate("ProfileManager",
                                        "JSON inválido no arquivo de perfil: %1")
                .arg(err.errorString()));
    }

    const QJsonObject root = doc.object();
    QJsonObject profileObj = root;
    if (root.contains(QStringLiteral("profile")) && root[QStringLiteral("profile")].isObject()) {
        if (root[QStringLiteral("schemaVersion")].toInt(1) != 1) {
            return ResultStatus::failure(
                ErrorCode::InvalidProfileSchema,
                QCoreApplication::translate("ProfileManager",
                                            "Versão de schema de perfil não suportada."));
        }
        profileObj = root[QStringLiteral("profile")].toObject();
    }

    bool ok = false;
    ScaleProfile parsed = ScaleProfile::fromJson(profileObj, &ok);
    if (!ok) {
        return ResultStatus::failure(
            ErrorCode::InvalidProfileSchema,
            QCoreApplication::translate(
                "ProfileManager",
                "O perfil importado contém campos não permitidos ou escalas fora de 80–200%."));
    }

    parsed.builtInSuggested = false;
    parsed.autoApplyOnMatchingTopology = false; // Never auto-enable automation from external file!
    parsed.id = QUuid::createUuid().toString(QUuid::Id128);

    if (parsedOut) {
        *parsedOut = std::move(parsed);
    }
    return ResultStatus::success();
}

ResultStatus ProfileManager::exportProfileToFile(const QString &id, const QString &filePath) const {
    const ScaleProfile *p = findById(id);
    if (!p) {
        return ResultStatus::failure(
            ErrorCode::InvalidProfileSchema,
            QCoreApplication::translate("ProfileManager", "Perfil não encontrado para exportação."));
    }

    QJsonObject wrapper;
    wrapper[QStringLiteral("schemaVersion")] = 1;
    wrapper[QStringLiteral("application")] = QStringLiteral("dscale");
    wrapper[QStringLiteral("profile")] = p->toJson();

    QSaveFile sf(filePath);
    if (!sf.open(QIODevice::WriteOnly)) {
        return ResultStatus::failure(
            ErrorCode::StorageError,
            QCoreApplication::translate("ProfileManager",
                                        "Não foi possível exportar o perfil para '%1'.")
                .arg(filePath));
    }
    sf.write(QJsonDocument(wrapper).toJson(QJsonDocument::Indented));
    if (!sf.commit()) {
        return ResultStatus::failure(
            ErrorCode::StorageError,
            QCoreApplication::translate("ProfileManager", "Falha ao concluir exportação do perfil."));
    }
    return ResultStatus::success();
}

ResultStatus ProfileManager::importProfileFromFile(const QString &filePath, QString *importedIdOut) {
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) {
        return ResultStatus::failure(
            ErrorCode::StorageError,
            QCoreApplication::translate("ProfileManager",
                                        "Não foi possível abrir o arquivo '%1'.")
                .arg(filePath));
    }
    const QByteArray bytes = f.read(70000);
    f.close();

    ScaleProfile parsed;
    const ResultStatus valRes = validateImportedProfileJson(bytes, &parsed);
    if (!valRes.ok()) {
        return valRes;
    }

    // Disambiguate name if another profile already has the exact same name
    if (findByName(parsed.name)) {
        parsed.name = QCoreApplication::translate("ProfileManager", "%1 (Importado)").arg(parsed.name);
    }

    return upsertProfile(std::move(parsed), importedIdOut);
}

LegacyPocInspection ProfileManager::inspectLegacyPoc(const QString &pocJsonPath) {
    LegacyPocInspection out;
    out.filePath = pocJsonPath.isEmpty()
                       ? (QDir::homePath() + QStringLiteral("/.config/deepin-display-scale.json"))
                       : pocJsonPath;

    if (!QFile::exists(out.filePath)) {
        return out;
    }
    out.found = true;

    QFile f(out.filePath);
    if (!f.open(QIODevice::ReadOnly)) {
        return out;
    }
    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(f.read(16384), &err);
    f.close();

    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return out;
    }

    const QJsonObject obj = doc.object();
    QStringList parts;
    for (auto it = obj.begin(); it != obj.end(); ++it) {
        if (!it.value().isDouble() || !isSafeDisplayText(it.key(), 32)) {
            return out;
        }
        const int pct = it.value().toInt();
        if (pct < kMinScalePercent || pct > kMaxScalePercent) {
            return out;
        }
        out.connectorScales[it.key()] = pct;
        parts << QStringLiteral("%1: %2%").arg(it.key()).arg(pct);
    }

    if (out.connectorScales.isEmpty()) {
        return out;
    }

    out.valid = true;
    out.summary = parts.join(QStringLiteral(", "));
    return out;
}

ResultStatus ProfileManager::importLegacyPocProfile(const DisplaySnapshot &currentSnapshot,
                                                    const QString &pocJsonPath,
                                                    QString *importedIdOut) {
    const LegacyPocInspection poc = inspectLegacyPoc(pocJsonPath);
    if (!poc.found || !poc.valid) {
        return ResultStatus::failure(
            ErrorCode::InvalidProfileSchema,
            QCoreApplication::translate(
                "ProfileManager",
                "Nenhuma preferência válida encontrada na prova de conceito anterior."));
    }

    ScaleProfile p;
    p.id = QUuid::createUuid().toString(QUuid::Id128);
    p.name = QStringLiteral("Importado (PoC anterior)");
    if (findByName(p.name)) {
        p.name = QStringLiteral("Importado (PoC %1)")
                     .arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm")));
    }
    p.builtInSuggested = false;
    p.autoApplyOnMatchingTopology = false;

    for (auto it = poc.connectorScales.cbegin(); it != poc.connectorScales.cend(); ++it) {
        ProfileMonitorEntry e;
        e.role = ProfileTargetRole::SpecificMonitor;
        e.preferredConnector = it.key();
        e.scalePercent = it.value();

        const OutputState *live = currentSnapshot.findOutputByName(it.key());
        if (live && live->connected && !live->persistentMonitorId.isEmpty()) {
            e.persistentMonitorId = live->persistentMonitorId;
            e.displayLabel = live->friendlyName();
        } else {
            e.persistentMonitorId = QStringLiteral("connector:%1").arg(it.key());
            e.displayLabel = it.key();
        }
        p.entries.push_back(std::move(e));
    }

    return upsertProfile(std::move(p), importedIdOut);
}

} // namespace dscale
