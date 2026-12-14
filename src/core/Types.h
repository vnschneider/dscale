#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QPoint>
#include <QRect>
#include <QSize>
#include <QString>
#include <QStringList>
#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace dscale {

constexpr int kMinScalePercent = 80;
constexpr int kMaxScalePercent = 200;
constexpr int kDefaultScalePercent = 100;
constexpr int kConfirmationTimeoutSeconds = 15;

struct Matrix3x3 {
    // Row-major 3x3 matrix in double precision alongside exact 16.16 XFixed values
    std::array<std::array<double, 3>, 3> m{{{1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}, {0.0, 0.0, 1.0}}};
    std::array<std::array<int32_t, 3>, 3> fixed{{{65536, 0, 0}, {0, 65536, 0}, {0, 0, 65536}}};

    static Matrix3x3 identity();
    static Matrix3x3 fromScalePercent(int scalePercent);
    static Matrix3x3 fromFixed(const int32_t raw[3][3]);

    bool operator==(const Matrix3x3 &other) const;
    bool operator!=(const Matrix3x3 &other) const { return !(*this == other); }

    QJsonObject toJson() const;
    static Matrix3x3 fromJson(const QJsonObject &obj);
};

enum class ScaleKind {
    UniformPercent, // Diagonal uniform matching an integer percentage (e.g. 80..200%)
    CustomMatrix,   // Non-uniform, fractional non-integer, shear, or perspective matrix
    Inactive,       // Output is disconnected or disabled (no active CRTC)
    Unknown
};

struct ScaleClassification {
    ScaleKind kind{ScaleKind::Unknown};
    int scalePercent{kDefaultScalePercent}; // Valid when kind == UniformPercent
    double effectivePercentX{100.0};
    double effectivePercentY{100.0};
    double factorX{1.0};
    double factorY{1.0};
};

class ScaleMath {
public:
    static int32_t doubleToFixed(double value);
    static double fixedToDouble(int32_t fixed);
    static double percentToFactor(int scalePercent);

    static ScaleClassification classifyMatrix(const Matrix3x3 &matrix);
    static QSize computeLogicalSize(const QSize &physicalModeSize,
                                    uint16_t rotationMask,
                                    const Matrix3x3 &matrix);
    static double computePhysicalPpi(const QSize &physicalModeSize,
                                     int mmWidth,
                                     int mmHeight);
    static QList<int> standardPresets();
};

enum class SessionKind {
    X11Native,
    Wayland,
    XWayland,
    HeadlessOrUnknown
};

QString sessionKindToString(SessionKind kind);

struct EdidInfo {
    bool present{false};
    QString vendorId;     // e.g. "LEN", "CMN"
    uint16_t productCode{0};
    uint32_t numericSerial{0};
    QString monitorName;  // From 0xFC or 0xFE descriptor
    QString serialString; // From 0xFF descriptor
    QString sha256Hash;   // Full SHA-256 hex of raw EDID
    int rawSizeBytes{0};

    QString displayLabel(const QString &fallbackConnector) const;
    QString shortHash() const;
    QJsonObject toJson(bool includeSensitive = false) const;
    static EdidInfo fromJson(const QJsonObject &obj);
};

struct PanningInfo {
    unsigned int left{0};
    unsigned int top{0};
    unsigned int width{0};
    unsigned int height{0};
    unsigned int trackLeft{0};
    unsigned int trackTop{0};
    unsigned int trackWidth{0};
    unsigned int trackHeight{0};
    int borderLeft{0};
    int borderTop{0};
    int borderRight{0};
    int borderBottom{0};

    bool isActive() const { return width > 0 || height > 0; }
    QJsonObject toJson() const;
    static PanningInfo fromJson(const QJsonObject &obj);
};

struct ModeInfo {
    uint64_t id{0};
    int width{0};
    int height{0};
    double refreshHz{0.0};
    bool preferred{false};
    bool current{false};

    QJsonObject toJson() const;
    static ModeInfo fromJson(const QJsonObject &obj);
};

struct OutputState {
    uint64_t outputId{0};
    QString name; // e.g. "eDP-1", "HDMI-1"
    bool connected{false};
    bool active{false};
    bool primary{false};

    uint64_t crtcId{0};
    uint64_t currentModeId{0};
    QSize physicalSize{0, 0};
    double refreshHz{0.0};
    uint16_t rotation{1}; // RR_Rotate_0 == 1

    QRect logicalRect{0, 0, 0, 0};
    int mmWidth{0};
    int mmHeight{0};
    double physicalPpi{0.0};

    Matrix3x3 currentTransform{Matrix3x3::identity()};
    QString currentFilter{"bilinear"};
    Matrix3x3 pendingTransform{Matrix3x3::identity()};
    QString pendingFilter{"bilinear"};
    bool hasPendingTransform{false};

    ScaleClassification scaleInfo;
    PanningInfo panning;
    EdidInfo edid;
    std::vector<ModeInfo> modes;
    const ModeInfo *findMode(uint64_t id) const;
    std::vector<uint64_t> possibleCrtcs;

    // Populated by inventory / MonitorManager
    QString persistentMonitorId;
    bool duplicateEdidAmbiguous{false};
    bool isMirrored{false};
    bool sharesCrtc{false};
    QStringList mirrorPeers;

    QString friendlyName() const;
    QString rotationString() const;
    QJsonObject toJson(bool includeSensitive = false) const;
    static OutputState fromJson(const QJsonObject &obj);
};

struct DisplaySnapshot {
    SessionKind sessionKind{SessionKind::HeadlessOrUnknown};
    QString displayName;
    int randrMajor{0};
    int randrMinor{0};

    QSize screenSize{0, 0};
    QSize screenMmSize{0, 0};
    QSize minScreenSize{320, 200};
    QSize maxScreenSize{16384, 16384};

    double deepinGlobalScale{1.0};
    int64_t capturedAtMs{0};

    std::vector<OutputState> outputs;

    const OutputState *findOutputByName(const QString &name) const;
    const OutputState *findOutputByPersistentId(const QString &id) const;
    std::vector<OutputState> connectedOutputs() const;
    std::vector<OutputState> activeOutputs() const;
    QString topologySignature() const;

    QJsonObject toJson(bool includeSensitive = false) const;
    static DisplaySnapshot fromJson(const QJsonObject &obj);
};

enum class ErrorCode {
    None = 0,
    NotX11Session,
    XConnectionFailed,
    RandRUnsupported,
    OutputNotFound,
    OutputInactiveOrDisconnected,
    ScaleOutOfRange,
    MirroredOutputUnsupported,
    CustomTransformProtected,
    FramebufferLimitExceeded,
    LayoutOverlapOrInvalid,
    TopologyChangedMidTransaction,
    TransactionInProgress,
    WatchdogStartFailed,
    ApplyFailed,
    VerificationMismatch,
    StorageError,
    InvalidProfileSchema
};

struct ResultStatus {
    ErrorCode code{ErrorCode::None};
    QString message;

    bool ok() const { return code == ErrorCode::None; }
    static ResultStatus success() { return {ErrorCode::None, QString()}; }
    static ResultStatus failure(ErrorCode c, const QString &msg) { return {c, msg}; }
};

struct CrtcOperation {
    uint64_t crtcId{0};
    std::vector<uint64_t> outputIds;
    QStringList outputNames;
    uint64_t modeId{0};
    uint16_t rotation{1};
    QRect targetLogicalRect;
    Matrix3x3 targetTransform{Matrix3x3::identity()};
    QString filter{"bilinear"};
    PanningInfo targetPanning;
    int targetScalePercent{100};
};

struct ApplyPlan {
    QSize currentScreenSize;
    QSize envelopeScreenSize;
    QSize targetScreenSize;
    uint64_t primaryOutputId{0};
    QString topologySignature;
    std::vector<CrtcOperation> crtcOps;
    QStringList warnings;

    QJsonObject toJson() const;
    static ApplyPlan fromJson(const QJsonObject &obj);
};

} // namespace dscale
