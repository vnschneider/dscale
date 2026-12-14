#include "core/Types.h"

#include <QCoreApplication>
#include <QDateTime>
#include <algorithm>
#include <cmath>

namespace dscale {

namespace {
constexpr double kFixedScale = 65536.0;
constexpr double kOffDiagEps = 1.5e-4;
constexpr double kUniformAxisEps = 2.0e-3;
constexpr double kIntegerPercentFactorEps = 2.0e-3;

// X11 RandR rotation bitmasks (from <X11/extensions/randr.h>)
constexpr uint16_t kRR_Rotate_0 = 1;
constexpr uint16_t kRR_Rotate_90 = 2;
constexpr uint16_t kRR_Rotate_180 = 4;
constexpr uint16_t kRR_Rotate_270 = 8;
constexpr uint16_t kRR_Reflect_X = 16;
constexpr uint16_t kRR_Reflect_Y = 32;
} // namespace

Matrix3x3 Matrix3x3::identity() {
    return Matrix3x3{};
}

Matrix3x3 Matrix3x3::fromScalePercent(int scalePercent) {
    if (scalePercent == 100 || scalePercent <= 0) {
        return identity();
    }
    const double factor = ScaleMath::percentToFactor(scalePercent);
    const int32_t fx = ScaleMath::doubleToFixed(factor);
    const double quantized = ScaleMath::fixedToDouble(fx);

    Matrix3x3 mat = identity();
    mat.fixed[0][0] = fx;
    mat.fixed[1][1] = fx;
    mat.m[0][0] = quantized;
    mat.m[1][1] = quantized;
    return mat;
}

Matrix3x3 Matrix3x3::fromFixed(const int32_t raw[3][3]) {
    Matrix3x3 mat;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            mat.fixed[r][c] = raw[r][c];
            mat.m[r][c] = ScaleMath::fixedToDouble(raw[r][c]);
        }
    }
    return mat;
}

bool Matrix3x3::operator==(const Matrix3x3 &other) const {
    return fixed == other.fixed;
}

QJsonObject Matrix3x3::toJson() const {
    QJsonArray rows;
    for (int r = 0; r < 3; ++r) {
        QJsonArray row;
        for (int c = 0; c < 3; ++c) {
            row.append(static_cast<qint64>(fixed[r][c]));
        }
        rows.append(row);
    }
    QJsonObject obj;
    obj[QStringLiteral("fixed")] = rows;
    return obj;
}

Matrix3x3 Matrix3x3::fromJson(const QJsonObject &obj) {
    const QJsonArray rows = obj[QStringLiteral("fixed")].toArray();
    if (rows.size() != 3) {
        return identity();
    }
    int32_t raw[3][3]{};
    for (int r = 0; r < 3; ++r) {
        const QJsonArray row = rows[r].toArray();
        if (row.size() != 3) {
            return identity();
        }
        for (int c = 0; c < 3; ++c) {
            raw[r][c] = static_cast<int32_t>(row[c].toInteger());
        }
    }
    return fromFixed(raw);
}

int32_t ScaleMath::doubleToFixed(double value) {
    // Matches Xrender's XDoubleToFixed(f) == ((XFixed)((f) * 65536))
    return static_cast<int32_t>(value * kFixedScale);
}

double ScaleMath::fixedToDouble(int32_t fixed) {
    return static_cast<double>(fixed) / kFixedScale;
}

double ScaleMath::percentToFactor(int scalePercent) {
    if (scalePercent <= 0) {
        return 1.0;
    }
    return 100.0 / static_cast<double>(scalePercent);
}

ScaleClassification ScaleMath::classifyMatrix(const Matrix3x3 &matrix) {
    ScaleClassification out;

    const bool offDiagZero =
        std::abs(matrix.m[0][1]) <= kOffDiagEps &&
        std::abs(matrix.m[0][2]) <= kOffDiagEps &&
        std::abs(matrix.m[1][0]) <= kOffDiagEps &&
        std::abs(matrix.m[1][2]) <= kOffDiagEps &&
        std::abs(matrix.m[2][0]) <= kOffDiagEps &&
        std::abs(matrix.m[2][1]) <= kOffDiagEps &&
        std::abs(matrix.m[2][2] - 1.0) <= kOffDiagEps;

    if (!offDiagZero || matrix.m[0][0] <= 0.05 || matrix.m[1][1] <= 0.05) {
        out.kind = ScaleKind::CustomMatrix;
        out.factorX = matrix.m[0][0];
        out.factorY = matrix.m[1][1];
        out.effectivePercentX = (matrix.m[0][0] > 1e-6) ? (100.0 / matrix.m[0][0]) : 0.0;
        out.effectivePercentY = (matrix.m[1][1] > 1e-6) ? (100.0 / matrix.m[1][1]) : 0.0;
        return out;
    }

    out.factorX = matrix.m[0][0];
    out.factorY = matrix.m[1][1];
    out.effectivePercentX = 100.0 / out.factorX;
    out.effectivePercentY = 100.0 / out.factorY;

    if (std::abs(out.factorX - out.factorY) > kUniformAxisEps) {
        out.kind = ScaleKind::CustomMatrix;
        return out;
    }

    const double meanFactor = 0.5 * (out.factorX + out.factorY);
    const double rawPercent = 100.0 / meanFactor;
    const int nearestPercent = static_cast<int>(std::lround(rawPercent));
    if (nearestPercent >= 25 && nearestPercent <= 400) {
        const double expectedFactor = 100.0 / static_cast<double>(nearestPercent);
        if (std::abs(meanFactor - expectedFactor) <= kIntegerPercentFactorEps) {
            out.kind = ScaleKind::UniformPercent;
            out.scalePercent = nearestPercent;
            return out;
        }
    }

    out.kind = ScaleKind::CustomMatrix;
    return out;
}

QSize ScaleMath::computeLogicalSize(const QSize &physicalModeSize,
                                    uint16_t rotationMask,
                                    const Matrix3x3 &matrix) {
    if (physicalModeSize.width() <= 0 || physicalModeSize.height() <= 0) {
        return {0, 0};
    }
    const bool swapped = (rotationMask & (kRR_Rotate_90 | kRR_Rotate_270)) != 0;
    const double baseW = swapped ? physicalModeSize.height() : physicalModeSize.width();
    const double baseH = swapped ? physicalModeSize.width() : physicalModeSize.height();

    // Transform the 4 corners of [0, baseW] x [0, baseH] using projective coordinates,
    // matching Xorg RandR's pixman_f_transform_bounds calculation.
    const std::array<std::pair<double, double>, 4> corners{{
        {0.0, 0.0},
        {baseW, 0.0},
        {0.0, baseH},
        {baseW, baseH},
    }};

    double minX = 1e18;
    double minY = 1e18;
    double maxX = -1e18;
    double maxY = -1e18;

    for (const auto &[cx, cy] : corners) {
        double tx = matrix.m[0][0] * cx + matrix.m[0][1] * cy + matrix.m[0][2];
        double ty = matrix.m[1][0] * cx + matrix.m[1][1] * cy + matrix.m[1][2];
        double tz = matrix.m[2][0] * cx + matrix.m[2][1] * cy + matrix.m[2][2];
        if (std::abs(tz) > 1e-9) {
            tx /= tz;
            ty /= tz;
        }
        minX = std::min(minX, tx);
        minY = std::min(minY, ty);
        maxX = std::max(maxX, tx);
        maxY = std::max(maxY, ty);
    }

    const int logicalW = std::max(1, static_cast<int>(std::ceil(maxX - minX - 1e-9)));
    const int logicalH = std::max(1, static_cast<int>(std::ceil(maxY - minY - 1e-9)));
    return {logicalW, logicalH};
}

double ScaleMath::computePhysicalPpi(const QSize &physicalModeSize, int mmWidth, int mmHeight) {
    if (physicalModeSize.width() <= 0 || physicalModeSize.height() <= 0 || mmWidth <= 0 || mmHeight <= 0) {
        return 0.0;
    }
    const double diagPx = std::hypot(static_cast<double>(physicalModeSize.width()),
                                     static_cast<double>(physicalModeSize.height()));
    const double diagInches = std::hypot(static_cast<double>(mmWidth),
                                         static_cast<double>(mmHeight)) / 25.4;
    if (diagInches <= 0.1) {
        return 0.0;
    }
    return diagPx / diagInches;
}

QList<int> ScaleMath::standardPresets() {
    return {80, 85, 90, 95, 100, 105, 110, 115, 120, 125, 130, 140, 150, 175, 200};
}

QString sessionKindToString(SessionKind kind) {
    switch (kind) {
    case SessionKind::X11Native:
        return QStringLiteral("x11");
    case SessionKind::Wayland:
        return QStringLiteral("wayland");
    case SessionKind::XWayland:
        return QStringLiteral("xwayland");
    case SessionKind::HeadlessOrUnknown:
        return QStringLiteral("unknown");
    }
    return QStringLiteral("unknown");
}

QString EdidInfo::displayLabel(const QString &fallbackConnector) const {
    if (!present) {
        return fallbackConnector;
    }
    if (!monitorName.isEmpty()) {
        if (!vendorId.isEmpty() && !monitorName.startsWith(vendorId, Qt::CaseInsensitive)) {
            return QStringLiteral("%1 %2").arg(vendorId, monitorName);
        }
        return monitorName;
    }
    if (!vendorId.isEmpty()) {
        return QStringLiteral("%1 (%2)").arg(vendorId, fallbackConnector);
    }
    return fallbackConnector;
}

QString EdidInfo::shortHash() const {
    return sha256Hash.left(12);
}

QJsonObject EdidInfo::toJson(bool includeSensitive) const {
    QJsonObject obj;
    obj[QStringLiteral("present")] = present;
    obj[QStringLiteral("vendorId")] = vendorId;
    obj[QStringLiteral("productCode")] = static_cast<int>(productCode);
    obj[QStringLiteral("monitorName")] = monitorName;
    obj[QStringLiteral("rawSizeBytes")] = rawSizeBytes;
    if (includeSensitive) {
        obj[QStringLiteral("sha256Hash")] = sha256Hash;
        obj[QStringLiteral("numericSerial")] = static_cast<qint64>(numericSerial);
        obj[QStringLiteral("serialString")] = serialString;
    } else {
        obj[QStringLiteral("edidFingerprint")] = shortHash();
    }
    return obj;
}

EdidInfo EdidInfo::fromJson(const QJsonObject &obj) {
    EdidInfo info;
    info.present = obj[QStringLiteral("present")].toBool();
    info.vendorId = obj[QStringLiteral("vendorId")].toString();
    info.productCode = static_cast<uint16_t>(obj[QStringLiteral("productCode")].toInt());
    info.numericSerial = static_cast<uint32_t>(obj[QStringLiteral("numericSerial")].toInteger());
    info.monitorName = obj[QStringLiteral("monitorName")].toString();
    info.serialString = obj[QStringLiteral("serialString")].toString();
    info.sha256Hash = obj[QStringLiteral("sha256Hash")].toString();
    info.rawSizeBytes = obj[QStringLiteral("rawSizeBytes")].toInt();
    return info;
}

QJsonObject PanningInfo::toJson() const {
    QJsonObject obj;
    obj[QStringLiteral("left")] = static_cast<int>(left);
    obj[QStringLiteral("top")] = static_cast<int>(top);
    obj[QStringLiteral("width")] = static_cast<int>(width);
    obj[QStringLiteral("height")] = static_cast<int>(height);
    obj[QStringLiteral("trackLeft")] = static_cast<int>(trackLeft);
    obj[QStringLiteral("trackTop")] = static_cast<int>(trackTop);
    obj[QStringLiteral("trackWidth")] = static_cast<int>(trackWidth);
    obj[QStringLiteral("trackHeight")] = static_cast<int>(trackHeight);
    obj[QStringLiteral("borderLeft")] = borderLeft;
    obj[QStringLiteral("borderTop")] = borderTop;
    obj[QStringLiteral("borderRight")] = borderRight;
    obj[QStringLiteral("borderBottom")] = borderBottom;
    return obj;
}

PanningInfo PanningInfo::fromJson(const QJsonObject &obj) {
    PanningInfo p;
    p.left = static_cast<unsigned int>(obj[QStringLiteral("left")].toInt());
    p.top = static_cast<unsigned int>(obj[QStringLiteral("top")].toInt());
    p.width = static_cast<unsigned int>(obj[QStringLiteral("width")].toInt());
    p.height = static_cast<unsigned int>(obj[QStringLiteral("height")].toInt());
    p.trackLeft = static_cast<unsigned int>(obj[QStringLiteral("trackLeft")].toInt());
    p.trackTop = static_cast<unsigned int>(obj[QStringLiteral("trackTop")].toInt());
    p.trackWidth = static_cast<unsigned int>(obj[QStringLiteral("trackWidth")].toInt());
    p.trackHeight = static_cast<unsigned int>(obj[QStringLiteral("trackHeight")].toInt());
    p.borderLeft = obj[QStringLiteral("borderLeft")].toInt();
    p.borderTop = obj[QStringLiteral("borderTop")].toInt();
    p.borderRight = obj[QStringLiteral("borderRight")].toInt();
    p.borderBottom = obj[QStringLiteral("borderBottom")].toInt();
    return p;
}

const ModeInfo *OutputState::findMode(uint64_t id) const {
    for (const auto &mode : modes) {
        if (mode.id == id) return &mode;
    }
    return nullptr;
}

QJsonObject ModeInfo::toJson() const {
    QJsonObject obj;
    obj[QStringLiteral("id")] = static_cast<qint64>(id);
    obj[QStringLiteral("width")] = width;
    obj[QStringLiteral("height")] = height;
    obj[QStringLiteral("refreshHz")] = std::round(refreshHz * 100.0) / 100.0;
    obj[QStringLiteral("preferred")] = preferred;
    obj[QStringLiteral("current")] = current;
    return obj;
}

ModeInfo ModeInfo::fromJson(const QJsonObject &obj) {
    ModeInfo m;
    m.id = static_cast<uint64_t>(obj[QStringLiteral("id")].toInteger());
    m.width = obj[QStringLiteral("width")].toInt();
    m.height = obj[QStringLiteral("height")].toInt();
    m.refreshHz = obj[QStringLiteral("refreshHz")].toDouble();
    m.preferred = obj[QStringLiteral("preferred")].toBool();
    m.current = obj[QStringLiteral("current")].toBool();
    return m;
}

QString OutputState::friendlyName() const {
    if (name.startsWith(QStringLiteral("eDP"), Qt::CaseInsensitive) ||
        name.startsWith(QStringLiteral("LVDS"), Qt::CaseInsensitive) ||
        name.startsWith(QStringLiteral("DSI"), Qt::CaseInsensitive)) {
        if (!edid.monitorName.isEmpty()) {
            return QCoreApplication::translate("OutputState", "Tela integrada (%1)").arg(edid.monitorName);
        }
        return QCoreApplication::translate("OutputState", "Tela integrada");
    }
    const QString label = edid.displayLabel(QString());
    if (!label.isEmpty()) {
        return label;
    }
    return QCoreApplication::translate("OutputState", "Monitor externo (%1)").arg(name);
}

QString OutputState::rotationString() const {
    QStringList parts;
    if (rotation & kRR_Rotate_90) {
        parts << QStringLiteral("left");
    } else if (rotation & kRR_Rotate_180) {
        parts << QStringLiteral("inverted");
    } else if (rotation & kRR_Rotate_270) {
        parts << QStringLiteral("right");
    } else {
        parts << QStringLiteral("normal");
    }
    if (rotation & kRR_Reflect_X) {
        parts << QStringLiteral("reflect-x");
    }
    if (rotation & kRR_Reflect_Y) {
        parts << QStringLiteral("reflect-y");
    }
    return parts.join(QLatin1Char('+'));
}

QJsonObject OutputState::toJson(bool includeSensitive) const {
    QJsonObject obj;
    obj[QStringLiteral("outputId")] = static_cast<qint64>(outputId);
    obj[QStringLiteral("name")] = name;
    obj[QStringLiteral("friendlyName")] = friendlyName();
    obj[QStringLiteral("connected")] = connected;
    obj[QStringLiteral("active")] = active;
    obj[QStringLiteral("primary")] = primary;
    obj[QStringLiteral("crtcId")] = static_cast<qint64>(crtcId);
    obj[QStringLiteral("currentModeId")] = static_cast<qint64>(currentModeId);
    obj[QStringLiteral("physicalWidth")] = physicalSize.width();
    obj[QStringLiteral("physicalHeight")] = physicalSize.height();
    obj[QStringLiteral("refreshHz")] = std::round(refreshHz * 100.0) / 100.0;
    obj[QStringLiteral("rotation")] = static_cast<int>(rotation);
    obj[QStringLiteral("rotationLabel")] = rotationString();
    obj[QStringLiteral("logicalX")] = logicalRect.x();
    obj[QStringLiteral("logicalY")] = logicalRect.y();
    obj[QStringLiteral("logicalWidth")] = logicalRect.width();
    obj[QStringLiteral("logicalHeight")] = logicalRect.height();
    obj[QStringLiteral("mmWidth")] = mmWidth;
    obj[QStringLiteral("mmHeight")] = mmHeight;
    obj[QStringLiteral("physicalPpi")] = std::round(physicalPpi * 10.0) / 10.0;
    obj[QStringLiteral("currentTransform")] = currentTransform.toJson();
    obj[QStringLiteral("currentFilter")] = currentFilter;
    obj[QStringLiteral("pendingTransform")] = pendingTransform.toJson();
    obj[QStringLiteral("pendingFilter")] = pendingFilter;
    obj[QStringLiteral("hasPendingTransform")] = hasPendingTransform;

    QString kindStr = QStringLiteral("unknown");
    if (scaleInfo.kind == ScaleKind::UniformPercent) {
        kindStr = QStringLiteral("uniform");
    } else if (scaleInfo.kind == ScaleKind::CustomMatrix) {
        kindStr = QStringLiteral("custom");
    } else if (scaleInfo.kind == ScaleKind::Inactive) {
        kindStr = QStringLiteral("inactive");
    }
    obj[QStringLiteral("scaleKind")] = kindStr;
    obj[QStringLiteral("scalePercent")] = scaleInfo.scalePercent;
    obj[QStringLiteral("effectivePercentX")] = std::round(scaleInfo.effectivePercentX * 100.0) / 100.0;
    obj[QStringLiteral("effectivePercentY")] = std::round(scaleInfo.effectivePercentY * 100.0) / 100.0;
    obj[QStringLiteral("panning")] = panning.toJson();
    obj[QStringLiteral("edid")] = edid.toJson(includeSensitive);
    obj[QStringLiteral("persistentMonitorId")] = includeSensitive
                                                     ? persistentMonitorId
                                                     : persistentMonitorId.left(20);
    obj[QStringLiteral("duplicateEdidAmbiguous")] = duplicateEdidAmbiguous;
    obj[QStringLiteral("isMirrored")] = isMirrored;
    obj[QStringLiteral("sharesCrtc")] = sharesCrtc;

    QJsonArray peersArr;
    for (const QString &p : mirrorPeers) {
        peersArr.append(p);
    }
    obj[QStringLiteral("mirrorPeers")] = peersArr;

    QJsonArray modesArr;
    for (const auto &m : modes) {
        modesArr.append(m.toJson());
    }
    obj[QStringLiteral("modes")] = modesArr;

    QJsonArray crtcsArr;
    for (uint64_t cid : possibleCrtcs) {
        crtcsArr.append(static_cast<qint64>(cid));
    }
    obj[QStringLiteral("possibleCrtcs")] = crtcsArr;
    return obj;
}

OutputState OutputState::fromJson(const QJsonObject &obj) {
    OutputState out;
    out.outputId = static_cast<uint64_t>(obj[QStringLiteral("outputId")].toInteger());
    out.name = obj[QStringLiteral("name")].toString();
    out.connected = obj[QStringLiteral("connected")].toBool();
    out.active = obj[QStringLiteral("active")].toBool();
    out.primary = obj[QStringLiteral("primary")].toBool();
    out.crtcId = static_cast<uint64_t>(obj[QStringLiteral("crtcId")].toInteger());
    out.currentModeId = static_cast<uint64_t>(obj[QStringLiteral("currentModeId")].toInteger());
    out.physicalSize = {obj[QStringLiteral("physicalWidth")].toInt(),
                        obj[QStringLiteral("physicalHeight")].toInt()};
    out.refreshHz = obj[QStringLiteral("refreshHz")].toDouble();
    out.rotation = static_cast<uint16_t>(obj[QStringLiteral("rotation")].toInt(1));
    out.logicalRect = QRect(obj[QStringLiteral("logicalX")].toInt(),
                            obj[QStringLiteral("logicalY")].toInt(),
                            obj[QStringLiteral("logicalWidth")].toInt(),
                            obj[QStringLiteral("logicalHeight")].toInt());
    out.mmWidth = obj[QStringLiteral("mmWidth")].toInt();
    out.mmHeight = obj[QStringLiteral("mmHeight")].toInt();
    out.physicalPpi = obj[QStringLiteral("physicalPpi")].toDouble();
    out.currentTransform = Matrix3x3::fromJson(obj[QStringLiteral("currentTransform")].toObject());
    out.currentFilter = obj[QStringLiteral("currentFilter")].toString(QStringLiteral("bilinear"));
    out.pendingTransform = Matrix3x3::fromJson(obj[QStringLiteral("pendingTransform")].toObject());
    out.pendingFilter = obj[QStringLiteral("pendingFilter")].toString(QStringLiteral("bilinear"));
    out.hasPendingTransform = obj[QStringLiteral("hasPendingTransform")].toBool();
    out.scaleInfo = out.active ? ScaleMath::classifyMatrix(out.currentTransform)
                               : ScaleClassification{ScaleKind::Inactive, 100, 100.0, 100.0, 1.0, 1.0};
    out.panning = PanningInfo::fromJson(obj[QStringLiteral("panning")].toObject());
    out.edid = EdidInfo::fromJson(obj[QStringLiteral("edid")].toObject());
    out.persistentMonitorId = obj[QStringLiteral("persistentMonitorId")].toString();
    out.duplicateEdidAmbiguous = obj[QStringLiteral("duplicateEdidAmbiguous")].toBool();
    out.isMirrored = obj[QStringLiteral("isMirrored")].toBool();
    out.sharesCrtc = obj[QStringLiteral("sharesCrtc")].toBool();

    for (const auto &v : obj[QStringLiteral("mirrorPeers")].toArray()) {
        out.mirrorPeers.append(v.toString());
    }
    for (const auto &v : obj[QStringLiteral("modes")].toArray()) {
        out.modes.push_back(ModeInfo::fromJson(v.toObject()));
    }
    for (const auto &v : obj[QStringLiteral("possibleCrtcs")].toArray()) {
        out.possibleCrtcs.push_back(static_cast<uint64_t>(v.toInteger()));
    }
    return out;
}

const OutputState *DisplaySnapshot::findOutputByName(const QString &name) const {
    for (const auto &o : outputs) {
        if (o.name == name) {
            return &o;
        }
    }
    return nullptr;
}

const OutputState *DisplaySnapshot::findOutputByPersistentId(const QString &id) const {
    for (const auto &o : outputs) {
        if (o.persistentMonitorId == id) {
            return &o;
        }
    }
    return nullptr;
}

std::vector<OutputState> DisplaySnapshot::connectedOutputs() const {
    std::vector<OutputState> res;
    for (const auto &o : outputs) {
        if (o.connected) {
            res.push_back(o);
        }
    }
    return res;
}

std::vector<OutputState> DisplaySnapshot::activeOutputs() const {
    std::vector<OutputState> res;
    for (const auto &o : outputs) {
        if (o.connected && o.active) {
            res.push_back(o);
        }
    }
    return res;
}

QString DisplaySnapshot::topologySignature() const {
    QStringList items;
    for (const auto &o : outputs) {
        if (!o.connected) {
            continue;
        }
        items << QStringLiteral("%1:%2:%3")
                     .arg(o.name,
                          o.active ? QStringLiteral("1") : QStringLiteral("0"),
                          o.persistentMonitorId.isEmpty() ? o.edid.shortHash() : o.persistentMonitorId);
    }
    items.sort();
    return items.join(QLatin1Char('|'));
}

QJsonObject DisplaySnapshot::toJson(bool includeSensitive) const {
    QJsonObject obj;
    obj[QStringLiteral("sessionKind")] = sessionKindToString(sessionKind);
    obj[QStringLiteral("displayName")] = displayName;
    obj[QStringLiteral("randrMajor")] = randrMajor;
    obj[QStringLiteral("randrMinor")] = randrMinor;
    obj[QStringLiteral("screenWidth")] = screenSize.width();
    obj[QStringLiteral("screenHeight")] = screenSize.height();
    obj[QStringLiteral("screenMmWidth")] = screenMmSize.width();
    obj[QStringLiteral("screenMmHeight")] = screenMmSize.height();
    obj[QStringLiteral("minScreenWidth")] = minScreenSize.width();
    obj[QStringLiteral("minScreenHeight")] = minScreenSize.height();
    obj[QStringLiteral("maxScreenWidth")] = maxScreenSize.width();
    obj[QStringLiteral("maxScreenHeight")] = maxScreenSize.height();
    obj[QStringLiteral("deepinGlobalScale")] = deepinGlobalScale;
    obj[QStringLiteral("capturedAtMs")] = static_cast<qint64>(capturedAtMs);

    QJsonArray outArr;
    for (const auto &o : outputs) {
        outArr.append(o.toJson(includeSensitive));
    }
    obj[QStringLiteral("outputs")] = outArr;
    return obj;
}

DisplaySnapshot DisplaySnapshot::fromJson(const QJsonObject &obj) {
    DisplaySnapshot snap;
    const QString sk = obj[QStringLiteral("sessionKind")].toString();
    if (sk == QStringLiteral("x11")) {
        snap.sessionKind = SessionKind::X11Native;
    } else if (sk == QStringLiteral("wayland")) {
        snap.sessionKind = SessionKind::Wayland;
    } else if (sk == QStringLiteral("xwayland")) {
        snap.sessionKind = SessionKind::XWayland;
    } else {
        snap.sessionKind = SessionKind::HeadlessOrUnknown;
    }
    snap.displayName = obj[QStringLiteral("displayName")].toString();
    snap.randrMajor = obj[QStringLiteral("randrMajor")].toInt();
    snap.randrMinor = obj[QStringLiteral("randrMinor")].toInt();
    snap.screenSize = {obj[QStringLiteral("screenWidth")].toInt(),
                       obj[QStringLiteral("screenHeight")].toInt()};
    snap.screenMmSize = {obj[QStringLiteral("screenMmWidth")].toInt(),
                         obj[QStringLiteral("screenMmHeight")].toInt()};
    snap.minScreenSize = {obj[QStringLiteral("minScreenWidth")].toInt(320),
                          obj[QStringLiteral("minScreenHeight")].toInt(200)};
    snap.maxScreenSize = {obj[QStringLiteral("maxScreenWidth")].toInt(16384),
                          obj[QStringLiteral("maxScreenHeight")].toInt(16384)};
    snap.deepinGlobalScale = obj[QStringLiteral("deepinGlobalScale")].toDouble(1.0);
    snap.capturedAtMs = obj[QStringLiteral("capturedAtMs")].toInteger();

    for (const auto &v : obj[QStringLiteral("outputs")].toArray()) {
        snap.outputs.push_back(OutputState::fromJson(v.toObject()));
    }
    return snap;
}

QJsonObject ApplyPlan::toJson() const {
    QJsonObject obj;
    obj[QStringLiteral("currentScreenWidth")] = currentScreenSize.width();
    obj[QStringLiteral("currentScreenHeight")] = currentScreenSize.height();
    obj[QStringLiteral("envelopeScreenWidth")] = envelopeScreenSize.width();
    obj[QStringLiteral("envelopeScreenHeight")] = envelopeScreenSize.height();
    obj[QStringLiteral("targetScreenWidth")] = targetScreenSize.width();
    obj[QStringLiteral("targetScreenHeight")] = targetScreenSize.height();
    obj[QStringLiteral("primaryOutputId")] = static_cast<qint64>(primaryOutputId);
    obj[QStringLiteral("topologySignature")] = topologySignature;

    QJsonArray opsArr;
    for (const auto &op : crtcOps) {
        QJsonObject o;
        o[QStringLiteral("crtcId")] = static_cast<qint64>(op.crtcId);
        QJsonArray outIds;
        for (uint64_t id : op.outputIds) {
            outIds.append(static_cast<qint64>(id));
        }
        o[QStringLiteral("outputIds")] = outIds;
        QJsonArray outNames;
        for (const QString &n : op.outputNames) {
            outNames.append(n);
        }
        o[QStringLiteral("outputNames")] = outNames;
        o[QStringLiteral("modeId")] = static_cast<qint64>(op.modeId);
        o[QStringLiteral("rotation")] = static_cast<int>(op.rotation);
        o[QStringLiteral("x")] = op.targetLogicalRect.x();
        o[QStringLiteral("y")] = op.targetLogicalRect.y();
        o[QStringLiteral("width")] = op.targetLogicalRect.width();
        o[QStringLiteral("height")] = op.targetLogicalRect.height();
        o[QStringLiteral("targetTransform")] = op.targetTransform.toJson();
        o[QStringLiteral("filter")] = op.filter;
        o[QStringLiteral("targetPanning")] = op.targetPanning.toJson();
        o[QStringLiteral("targetScalePercent")] = op.targetScalePercent;
        opsArr.append(o);
    }
    obj[QStringLiteral("crtcOps")] = opsArr;

    QJsonArray warnArr;
    for (const QString &w : warnings) {
        warnArr.append(w);
    }
    obj[QStringLiteral("warnings")] = warnArr;
    return obj;
}

ApplyPlan ApplyPlan::fromJson(const QJsonObject &obj) {
    ApplyPlan p;
    p.currentScreenSize = {obj[QStringLiteral("currentScreenWidth")].toInt(),
                           obj[QStringLiteral("currentScreenHeight")].toInt()};
    p.envelopeScreenSize = {obj[QStringLiteral("envelopeScreenWidth")].toInt(),
                            obj[QStringLiteral("envelopeScreenHeight")].toInt()};
    p.targetScreenSize = {obj[QStringLiteral("targetScreenWidth")].toInt(),
                          obj[QStringLiteral("targetScreenHeight")].toInt()};
    p.primaryOutputId = static_cast<uint64_t>(obj[QStringLiteral("primaryOutputId")].toInteger());
    p.topologySignature = obj[QStringLiteral("topologySignature")].toString();

    for (const auto &v : obj[QStringLiteral("crtcOps")].toArray()) {
        const QJsonObject o = v.toObject();
        CrtcOperation op;
        op.crtcId = static_cast<uint64_t>(o[QStringLiteral("crtcId")].toInteger());
        for (const auto &idVal : o[QStringLiteral("outputIds")].toArray()) {
            op.outputIds.push_back(static_cast<uint64_t>(idVal.toInteger()));
        }
        for (const auto &nVal : o[QStringLiteral("outputNames")].toArray()) {
            op.outputNames.append(nVal.toString());
        }
        op.modeId = static_cast<uint64_t>(o[QStringLiteral("modeId")].toInteger());
        op.rotation = static_cast<uint16_t>(o[QStringLiteral("rotation")].toInt(1));
        op.targetLogicalRect = QRect(o[QStringLiteral("x")].toInt(),
                                     o[QStringLiteral("y")].toInt(),
                                     o[QStringLiteral("width")].toInt(),
                                     o[QStringLiteral("height")].toInt());
        op.targetTransform = Matrix3x3::fromJson(o[QStringLiteral("targetTransform")].toObject());
        op.filter = o[QStringLiteral("filter")].toString(QStringLiteral("bilinear"));
        op.targetPanning = PanningInfo::fromJson(o[QStringLiteral("targetPanning")].toObject());
        op.targetScalePercent = o[QStringLiteral("targetScalePercent")].toInt(100);
        p.crtcOps.push_back(std::move(op));
    }
    for (const auto &v : obj[QStringLiteral("warnings")].toArray()) {
        p.warnings.append(v.toString());
    }
    return p;
}

} // namespace dscale
