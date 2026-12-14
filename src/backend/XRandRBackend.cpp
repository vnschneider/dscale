#include "backend/XRandRBackend.h"

#include "core/EdidParser.h"
#include "core/LayoutManager.h"
#include "core/MonitorManager.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDateTime>
#include <QMutexLocker>
#include <QRecursiveMutex>

#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/extensions/Xrandr.h>
#include <X11/extensions/Xrender.h>

#include <cmath>
#include <cstring>

namespace dscale {

namespace {

QRecursiveMutex g_xErrorMutex;
int g_xTrapDepth = 0;
int g_lastXErrorCode = 0;
XErrorHandler g_savedOuterHandler = nullptr;

int trappedXErrorHandler(Display * /*dpy*/, XErrorEvent *err) {
    if (err) {
        g_lastXErrorCode = err->error_code;
    }
    return 0;
}

class ScopedXErrorTrap {
public:
    ScopedXErrorTrap() : lock_(&g_xErrorMutex) {
        g_lastXErrorCode = 0;
        if (g_xTrapDepth == 0) {
            g_savedOuterHandler = XSetErrorHandler(trappedXErrorHandler);
        }
        ++g_xTrapDepth;
    }
    ~ScopedXErrorTrap() {
        --g_xTrapDepth;
        if (g_xTrapDepth == 0) {
            XSetErrorHandler(g_savedOuterHandler);
            g_savedOuterHandler = nullptr;
        }
    }
    int errorCode() const { return g_lastXErrorCode; }
    void reset() { g_lastXErrorCode = 0; }

private:
    QMutexLocker<QRecursiveMutex> lock_;
};

int pixelsTo96DpiMm(int pixels) {
    return std::max(1, static_cast<int>(std::lround(static_cast<double>(pixels) * 25.4 / 96.0)));
}

double computeModeRefreshHz(const XRRModeInfo &mode) {
    if (mode.hTotal == 0 || mode.vTotal == 0 || mode.dotClock == 0) {
        return 0.0;
    }
    double vTotal = static_cast<double>(mode.vTotal);
    if (mode.modeFlags & RR_DoubleScan) {
        vTotal *= 2.0;
    }
    if (mode.modeFlags & RR_Interlace) {
        vTotal *= 0.5;
    }
    return static_cast<double>(mode.dotClock) / (static_cast<double>(mode.hTotal) * vTotal);
}

Matrix3x3 xTransformToMatrix(const XTransform &xt) {
    int32_t raw[3][3]{};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            raw[r][c] = static_cast<int32_t>(xt.matrix[r][c]);
        }
    }
    return Matrix3x3::fromFixed(raw);
}

XTransform matrixToXTransform(const Matrix3x3 &m) {
    XTransform xt{};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            xt.matrix[r][c] = static_cast<XFixed>(m.fixed[r][c]);
        }
    }
    return xt;
}

QByteArray readOutputEdidBytes(Display *dpy, RROutput output) {
    const char *atomNames[] = {"EDID", "EDID_DATA"};
    for (const char *atomName : atomNames) {
        Atom edidAtom = XInternAtom(dpy, atomName, True);
        if (edidAtom == None) {
            continue;
        }
        Atom actualType = None;
        int actualFormat = 0;
        unsigned long nitems = 0;
        unsigned long bytesAfter = 0;
        unsigned char *prop = nullptr;

        const int rc = XRRGetOutputProperty(dpy,
                                            output,
                                            edidAtom,
                                            0,
                                            1024,
                                            False,
                                            False,
                                            AnyPropertyType,
                                            &actualType,
                                            &actualFormat,
                                            &nitems,
                                            &bytesAfter,
                                            &prop);
        if (rc == Success && prop != nullptr) {
            QByteArray bytes;
            if (actualFormat == 8 && nitems > 0) {
                bytes = QByteArray(reinterpret_cast<const char *>(prop), static_cast<int>(nitems));
            }
            XFree(prop);
            if (!bytes.isEmpty()) {
                return bytes;
            }
        }
    }
    return {};
}

bool hasXWaylandExtensionOrOutputs(Display *dpy, XRRScreenResources *res) {
    int majorOpcode = 0;
    int firstEvent = 0;
    int firstError = 0;
    if (XQueryExtension(dpy, "XWAYLAND", &majorOpcode, &firstEvent, &firstError)) {
        return true;
    }
    if (res) {
        for (int i = 0; i < res->noutput; ++i) {
            XRROutputInfo *oi = XRRGetOutputInfo(dpy, res, res->outputs[i]);
            if (oi) {
                const QString name = QString::fromUtf8(oi->name, oi->nameLen);
                XRRFreeOutputInfo(oi);
                if (name.startsWith(QStringLiteral("XWAYLAND"), Qt::CaseInsensitive)) {
                    return true;
                }
            }
        }
    }
    return false;
}

} // namespace

XRandRBackend::XRandRBackend(QObject *parent) : DisplayBackend(parent) {}

XRandRBackend::~XRandRBackend() {
    stopEventMonitoring();
}

SessionKind XRandRBackend::detectSessionKind() const {
    const QString sessionType = qEnvironmentVariable("XDG_SESSION_TYPE").trimmed().toLower();
    const QString waylandDisplay = qEnvironmentVariable("WAYLAND_DISPLAY").trimmed();
    const QString xDisplay = qEnvironmentVariable("DISPLAY").trimmed();

    if (sessionType == QStringLiteral("wayland") || !waylandDisplay.isEmpty()) {
        if (!xDisplay.isEmpty()) {
            return SessionKind::XWayland;
        }
        return SessionKind::Wayland;
    }

    if (xDisplay.isEmpty()) {
        return SessionKind::HeadlessOrUnknown;
    }

    ScopedXErrorTrap trap;
    Display *dpy = XOpenDisplay(nullptr);
    if (!dpy) {
        return SessionKind::HeadlessOrUnknown;
    }

    SessionKind detected = SessionKind::X11Native;
    if (hasXWaylandExtensionOrOutputs(dpy, nullptr)) {
        detected = SessionKind::XWayland;
    }
    XCloseDisplay(dpy);
    return detected;
}

bool XRandRBackend::canModifyDisplay(QString *reasonOut) const {
    const SessionKind kind = detectSessionKind();
    if (kind == SessionKind::X11Native) {
        return true;
    }
    if (reasonOut) {
        if (kind == SessionKind::Wayland || kind == SessionKind::XWayland) {
            *reasonOut = QCoreApplication::translate(
                "XRandRBackend",
                "Escrita XRandR bloqueada: sessão Wayland/XWayland detectada.");
        } else {
            *reasonOut = QCoreApplication::translate(
                "XRandRBackend",
                "Não foi possível conectar a um servidor X11 ativo.");
        }
    }
    return false;
}

double XRandRBackend::queryDeepinGlobalScale() {
    if (!QDBusConnection::sessionBus().isConnected()) {
        return 1.0;
    }
    QDBusMessage msg = QDBusMessage::createMethodCall(
        QStringLiteral("org.deepin.dde.Appearance1"),
        QStringLiteral("/org/deepin/dde/Appearance1"),
        QStringLiteral("org.deepin.dde.Appearance1"),
        QStringLiteral("GetScaleFactor"));
    const QDBusMessage reply = QDBusConnection::sessionBus().call(msg, QDBus::Block, 300);
    if (reply.type() == QDBusMessage::ReplyMessage && !reply.arguments().isEmpty()) {
        const double val = reply.arguments().first().toDouble();
        if (val >= 0.5 && val <= 4.0) {
            return val;
        }
    }
    return 1.0;
}

SnapshotReadResult XRandRBackend::readSnapshot(bool forceHardwareProbe) {
    SnapshotReadResult res;
    res.snapshot.capturedAtMs = QDateTime::currentMSecsSinceEpoch();
    res.snapshot.displayName = qEnvironmentVariable("DISPLAY");
    res.snapshot.deepinGlobalScale = queryDeepinGlobalScale();

    const QString envSession = qEnvironmentVariable("XDG_SESSION_TYPE").trimmed().toLower();
    const QString envWayland = qEnvironmentVariable("WAYLAND_DISPLAY").trimmed();

    if (res.snapshot.displayName.isEmpty()) {
        if (envSession == QStringLiteral("wayland") || !envWayland.isEmpty()) {
            res.snapshot.sessionKind = SessionKind::Wayland;
            res.status = ResultStatus::failure(
                ErrorCode::NotX11Session,
                QCoreApplication::translate("XRandRBackend",
                                            "Sessão Wayland pura detectada sem DISPLAY X11."));
        } else {
            res.snapshot.sessionKind = SessionKind::HeadlessOrUnknown;
            res.status = ResultStatus::failure(
                ErrorCode::XConnectionFailed,
                QCoreApplication::translate("XRandRBackend",
                                            "Variável DISPLAY ausente; nenhuma sessão X11 ativa."));
        }
        return res;
    }

    ScopedXErrorTrap trap;
    Display *dpy = XOpenDisplay(nullptr);
    if (!dpy) {
        res.snapshot.sessionKind = SessionKind::HeadlessOrUnknown;
        res.status = ResultStatus::failure(
            ErrorCode::XConnectionFailed,
            QCoreApplication::translate("XRandRBackend",
                                        "Falha ao abrir conexão X11 em '%1'.")
                .arg(res.snapshot.displayName));
        return res;
    }

    int evBase = 0;
    int errBase = 0;
    int major = 0;
    int minor = 0;
    if (!XRRQueryExtension(dpy, &evBase, &errBase) || !XRRQueryVersion(dpy, &major, &minor) ||
        (major < 1 || (major == 1 && minor < 3))) {
        XCloseDisplay(dpy);
        res.status = ResultStatus::failure(
            ErrorCode::RandRUnsupported,
            QCoreApplication::translate("XRandRBackend",
                                        "Extensão XRandR >= 1.3 não suportada pelo servidor X."));
        return res;
    }

    res.snapshot.randrMajor = major;
    res.snapshot.randrMinor = minor;

    const int screen = DefaultScreen(dpy);
    const Window root = RootWindow(dpy, screen);

    XWindowAttributes rootAttr{};
    if (XGetWindowAttributes(dpy, root, &rootAttr)) {
        res.snapshot.screenSize = {rootAttr.width, rootAttr.height};
    } else {
        res.snapshot.screenSize = {DisplayWidth(dpy, screen), DisplayHeight(dpy, screen)};
    }
    res.snapshot.screenMmSize = {DisplayWidthMM(dpy, screen), DisplayHeightMM(dpy, screen)};

    int minW = 320, minH = 200, maxW = 16384, maxH = 16384;
    if (XRRGetScreenSizeRange(dpy, root, &minW, &minH, &maxW, &maxH)) {
        res.snapshot.minScreenSize = {minW, minH};
        res.snapshot.maxScreenSize = {maxW, maxH};
    }

    XRRScreenResources *sr = forceHardwareProbe ? XRRGetScreenResources(dpy, root)
                                                : XRRGetScreenResourcesCurrent(dpy, root);
    if (!sr) {
        XCloseDisplay(dpy);
        res.status = ResultStatus::failure(
            ErrorCode::RandRUnsupported,
            QCoreApplication::translate("XRandRBackend",
                                        "XRRGetScreenResources retornou nulo."));
        return res;
    }

    if (envSession == QStringLiteral("wayland") || !envWayland.isEmpty() ||
        hasXWaylandExtensionOrOutputs(dpy, sr)) {
        res.snapshot.sessionKind = SessionKind::XWayland;
    } else {
        res.snapshot.sessionKind = SessionKind::X11Native;
    }

    const RROutput primaryOutput = XRRGetOutputPrimary(dpy, root);

    for (int i = 0; i < sr->noutput; ++i) {
        const RROutput outXid = sr->outputs[i];
        XRROutputInfo *oi = XRRGetOutputInfo(dpy, sr, outXid);
        if (!oi) {
            continue;
        }

        OutputState out;
        out.outputId = static_cast<uint64_t>(outXid);
        out.name = QString::fromUtf8(oi->name, oi->nameLen);
        out.connected = (oi->connection == RR_Connected);
        out.primary = (outXid == primaryOutput);
        out.mmWidth = static_cast<int>(oi->mm_width);
        out.mmHeight = static_cast<int>(oi->mm_height);

        for (int c = 0; c < oi->ncrtc; ++c) {
            out.possibleCrtcs.push_back(static_cast<uint64_t>(oi->crtcs[c]));
        }

        // Map output modes
        for (int m = 0; m < oi->nmode; ++m) {
            const RRMode modeXid = oi->modes[m];
            for (int sm = 0; sm < sr->nmode; ++sm) {
                if (sr->modes[sm].id == modeXid) {
                    ModeInfo mi;
                    mi.id = static_cast<uint64_t>(modeXid);
                    mi.width = static_cast<int>(sr->modes[sm].width);
                    mi.height = static_cast<int>(sr->modes[sm].height);
                    mi.refreshHz = computeModeRefreshHz(sr->modes[sm]);
                    mi.preferred = (m < oi->npreferred);
                    out.modes.push_back(mi);
                    break;
                }
            }
        }

        if (out.connected) {
            const QByteArray edidBytes = readOutputEdidBytes(dpy, outXid);
            out.edid = EdidParser::parse(edidBytes);
        }

        if (oi->crtc != None) {
            XRRCrtcInfo *ci = XRRGetCrtcInfo(dpy, sr, oi->crtc);
            if (ci && ci->mode != None) {
                out.active = true;
                out.crtcId = static_cast<uint64_t>(oi->crtc);
                out.currentModeId = static_cast<uint64_t>(ci->mode);
                out.rotation = static_cast<uint16_t>(ci->rotation);
                out.logicalRect = QRect(ci->x,
                                        ci->y,
                                        static_cast<int>(ci->width),
                                        static_cast<int>(ci->height));

                for (auto &mi : out.modes) {
                    if (mi.id == out.currentModeId) {
                        mi.current = true;
                        out.physicalSize = {mi.width, mi.height};
                        out.refreshHz = mi.refreshHz;
                        break;
                    }
                }
                if (out.physicalSize.isEmpty()) {
                    for (int sm = 0; sm < sr->nmode; ++sm) {
                        if (sr->modes[sm].id == ci->mode) {
                            out.physicalSize = {static_cast<int>(sr->modes[sm].width),
                                                static_cast<int>(sr->modes[sm].height)};
                            out.refreshHz = computeModeRefreshHz(sr->modes[sm]);
                            break;
                        }
                    }
                }

                XRRCrtcTransformAttributes *ta = nullptr;
                if (XRRGetCrtcTransform(dpy, oi->crtc, &ta) && ta != nullptr) {
                    out.currentTransform = xTransformToMatrix(ta->currentTransform);
                    out.currentFilter = ta->currentFilter
                                            ? QString::fromLatin1(ta->currentFilter)
                                            : QStringLiteral("bilinear");
                    out.pendingTransform = xTransformToMatrix(ta->pendingTransform);
                    out.pendingFilter = ta->pendingFilter
                                            ? QString::fromLatin1(ta->pendingFilter)
                                            : QStringLiteral("bilinear");
                    out.hasPendingTransform = (out.currentTransform != out.pendingTransform) ||
                                              (out.currentFilter != out.pendingFilter);
                    XFree(ta);
                }

                XRRPanning *pan = XRRGetPanning(dpy, sr, oi->crtc);
                if (pan) {
                    out.panning.left = pan->left;
                    out.panning.top = pan->top;
                    out.panning.width = pan->width;
                    out.panning.height = pan->height;
                    out.panning.trackLeft = pan->track_left;
                    out.panning.trackTop = pan->track_top;
                    out.panning.trackWidth = pan->track_width;
                    out.panning.trackHeight = pan->track_height;
                    out.panning.borderLeft = pan->border_left;
                    out.panning.borderTop = pan->border_top;
                    out.panning.borderRight = pan->border_right;
                    out.panning.borderBottom = pan->border_bottom;
                    XRRFreePanning(pan);
                }

                out.scaleInfo = ScaleMath::classifyMatrix(out.currentTransform);
            }
            if (ci) {
                XRRFreeCrtcInfo(ci);
            }
        }

        if (!out.active) {
            out.scaleInfo.kind = ScaleKind::Inactive;
            out.scaleInfo.scalePercent = 100;
            // Populate preferred physical size for UI display even when inactive
            for (const auto &mi : out.modes) {
                if (mi.preferred) {
                    out.physicalSize = {mi.width, mi.height};
                    out.refreshHz = mi.refreshHz;
                    break;
                }
            }
        }

        out.physicalPpi =
            ScaleMath::computePhysicalPpi(out.physicalSize, out.mmWidth, out.mmHeight);

        res.snapshot.outputs.push_back(std::move(out));
        XRRFreeOutputInfo(oi);
    }

    XRRFreeScreenResources(sr);
    XCloseDisplay(dpy);

    MonitorManager::enrichInventory(res.snapshot);
    res.status = ResultStatus::success();
    return res;
}

ResultStatus XRandRBackend::startEventMonitoring() {
    if (eventDisplay_) {
        return ResultStatus::success();
    }

    ScopedXErrorTrap trap;
    eventDisplay_ = XOpenDisplay(nullptr);
    if (!eventDisplay_) {
        return ResultStatus::failure(
            ErrorCode::XConnectionFailed,
            QCoreApplication::translate("XRandRBackend",
                                        "Falha ao abrir conexão de eventos XRandR."));
    }

    if (!XRRQueryExtension(eventDisplay_, &rrEventBase_, &rrErrorBase_)) {
        XCloseDisplay(eventDisplay_);
        eventDisplay_ = nullptr;
        return ResultStatus::failure(
            ErrorCode::RandRUnsupported,
            QCoreApplication::translate("XRandRBackend",
                                        "Extensão XRandR indisponível para eventos."));
    }

    const Window root = DefaultRootWindow(eventDisplay_);
    XRRSelectInput(eventDisplay_,
                   root,
                   RRScreenChangeNotifyMask | RRCrtcChangeNotifyMask | RROutputChangeNotifyMask |
                       RROutputPropertyNotifyMask);
    XFlush(eventDisplay_);

    const int fd = ConnectionNumber(eventDisplay_);
    socketNotifier_ = new QSocketNotifier(fd, QSocketNotifier::Read, this);
    connect(socketNotifier_, &QSocketNotifier::activated, this, &XRandRBackend::onXSocketActivated);
    return ResultStatus::success();
}

void XRandRBackend::stopEventMonitoring() {
    if (socketNotifier_) {
        socketNotifier_->setEnabled(false);
        delete socketNotifier_;
        socketNotifier_ = nullptr;
    }
    if (eventDisplay_) {
        ScopedXErrorTrap trap;
        XCloseDisplay(eventDisplay_);
        eventDisplay_ = nullptr;
    }
}

void XRandRBackend::onXSocketActivated() {
    if (!eventDisplay_) {
        return;
    }
    ScopedXErrorTrap trap;
    bool relevant = false;
    while (XPending(eventDisplay_) > 0) {
        XEvent ev{};
        XNextEvent(eventDisplay_, &ev);
        XRRUpdateConfiguration(&ev);
        if (ev.type == rrEventBase_ + RRScreenChangeNotify ||
            ev.type == rrEventBase_ + RRNotify) {
            relevant = true;
        }
    }
    if (relevant) {
        Q_EMIT rawDisplayEvent();
    }
}

ResultStatus XRandRBackend::applyPlan(const ApplyPlan &plan) {
    QString denyReason;
    if (!canModifyDisplay(&denyReason)) {
        return ResultStatus::failure(ErrorCode::NotX11Session, denyReason);
    }

    if (plan.crtcOps.empty()) {
        return ResultStatus::failure(
            ErrorCode::OutputInactiveOrDisconnected,
            QCoreApplication::translate("XRandRBackend", "Plano vazio: nenhum CRTC ativo para aplicar."));
    }

    // Re-read current snapshot right before modifying to confirm topology has not changed
    const SnapshotReadResult preCheck = readSnapshot(false);
    if (!preCheck.status.ok()) {
        return preCheck.status;
    }
    if (!plan.topologySignature.isEmpty() &&
        preCheck.snapshot.topologySignature() != plan.topologySignature) {
        return ResultStatus::failure(
            ErrorCode::TopologyChangedMidTransaction,
            QCoreApplication::translate(
                "XRandRBackend",
                "A topologia de monitores mudou antes da aplicação. Operação cancelada com segurança."));
    }

    {
        ScopedXErrorTrap trap;
        Display *dpy = XOpenDisplay(nullptr);
    if (!dpy) {
        return ResultStatus::failure(
            ErrorCode::XConnectionFailed,
            QCoreApplication::translate("XRandRBackend", "Falha ao conectar ao servidor X11."));
    }

    const int screen = DefaultScreen(dpy);
    const Window root = RootWindow(dpy, screen);
    XRRScreenResources *sr = XRRGetScreenResourcesCurrent(dpy, root);
    if (!sr) {
        XCloseDisplay(dpy);
        return ResultStatus::failure(
            ErrorCode::RandRUnsupported,
            QCoreApplication::translate("XRandRBackend", "Falha ao obter recursos RandR para escrita."));
    }

    // Stage 1: Expand framebuffer to safe union envelope so existing AND new CRTC geometries fit
    const QSize curFb = preCheck.snapshot.screenSize;
    const QSize envFb(std::max({curFb.width(), plan.envelopeScreenSize.width(), plan.targetScreenSize.width()}),
                      std::max({curFb.height(), plan.envelopeScreenSize.height(), plan.targetScreenSize.height()}));

    if (envFb.width() > curFb.width() || envFb.height() > curFb.height()) {
        trap.reset();
        XRRSetScreenSize(dpy,
                         root,
                         envFb.width(),
                         envFb.height(),
                         pixelsTo96DpiMm(envFb.width()),
                         pixelsTo96DpiMm(envFb.height()));
        XSync(dpy, False);
        if (trap.errorCode() != 0) {
            const int err = trap.errorCode();
            XRRFreeScreenResources(sr);
            XCloseDisplay(dpy);
            return ResultStatus::failure(
                ErrorCode::ApplyFailed,
                QCoreApplication::translate(
                    "XRandRBackend",
                    "Erro X11 (%1) ao expandir framebuffer para envelope %2×%3.")
                    .arg(err)
                    .arg(envFb.width())
                    .arg(envFb.height()));
        }
    }

    // Stage 2: Apply transforms, clear/update panning, and reconfigure each CRTC
    for (const auto &op : plan.crtcOps) {
        trap.reset();
        const RRCrtc crtc = static_cast<RRCrtc>(op.crtcId);

        // Reset panning before shrinking CRTC logical area so panning never overrides CRTC bounds
        XRRPanning *curPan = XRRGetPanning(dpy, sr, crtc);
        if (curPan) {
            curPan->left = op.targetPanning.left;
            curPan->top = op.targetPanning.top;
            curPan->width = op.targetPanning.width;
            curPan->height = op.targetPanning.height;
            curPan->track_left = op.targetPanning.trackLeft;
            curPan->track_top = op.targetPanning.trackTop;
            curPan->track_width = op.targetPanning.trackWidth;
            curPan->track_height = op.targetPanning.trackHeight;
            curPan->border_left = op.targetPanning.borderLeft;
            curPan->border_top = op.targetPanning.borderTop;
            curPan->border_right = op.targetPanning.borderRight;
            curPan->border_bottom = op.targetPanning.borderBottom;
            XRRSetPanning(dpy, sr, crtc, curPan);
            XRRFreePanning(curPan);
        }

        XTransform xt = matrixToXTransform(op.targetTransform);
        const QByteArray filterBytes =
            (op.filter.isEmpty() ? QByteArrayLiteral("bilinear") : op.filter.toLatin1());
        XRRSetCrtcTransform(dpy, crtc, &xt, filterBytes.constData(), nullptr, 0);

        std::vector<RROutput> xOutputs;
        xOutputs.reserve(op.outputIds.size());
        for (uint64_t oid : op.outputIds) {
            xOutputs.push_back(static_cast<RROutput>(oid));
        }

        const Status st = XRRSetCrtcConfig(dpy,
                                           sr,
                                           crtc,
                                           CurrentTime,
                                           op.targetLogicalRect.x(),
                                           op.targetLogicalRect.y(),
                                           static_cast<RRMode>(op.modeId),
                                           static_cast<Rotation>(op.rotation),
                                           xOutputs.data(),
                                           static_cast<int>(xOutputs.size()));
        XSync(dpy, False);

        if (st != RRSetConfigSuccess || trap.errorCode() != 0) {
            const int err = trap.errorCode();
            XRRFreeScreenResources(sr);
            XCloseDisplay(dpy);
            return ResultStatus::failure(
                ErrorCode::ApplyFailed,
                QCoreApplication::translate(
                    "XRandRBackend",
                    "Falha ao configurar CRTC de (%1): status=%2, erro X11=%3.")
                    .arg(op.outputNames.join(QStringLiteral(", ")))
                    .arg(static_cast<int>(st))
                    .arg(err));
        }
    }

    if (plan.primaryOutputId != 0) {
        trap.reset();
        XRRSetOutputPrimary(dpy, root, static_cast<RROutput>(plan.primaryOutputId));
        XSync(dpy, False);
    }

    // Stage 3: Shrink framebuffer from union envelope down to exact targetScreenSize
    if (plan.targetScreenSize != envFb) {
        trap.reset();
        XRRSetScreenSize(dpy,
                         root,
                         plan.targetScreenSize.width(),
                         plan.targetScreenSize.height(),
                         pixelsTo96DpiMm(plan.targetScreenSize.width()),
                         pixelsTo96DpiMm(plan.targetScreenSize.height()));
        XSync(dpy, False);
        if (trap.errorCode() != 0) {
            const int err = trap.errorCode();
            XRRFreeScreenResources(sr);
            XCloseDisplay(dpy);
            return ResultStatus::failure(
                ErrorCode::ApplyFailed,
                QCoreApplication::translate(
                    "XRandRBackend",
                    "Erro X11 (%1) ao ajustar framebuffer final para %2×%3.")
                    .arg(err)
                    .arg(plan.targetScreenSize.width())
                    .arg(plan.targetScreenSize.height()));
        }
    }

        XRRFreeScreenResources(sr);
        XCloseDisplay(dpy);
    }

    // Stage 4: Read back real X11 state and verify convergence
    const SnapshotReadResult postCheck = readSnapshot(false);
    if (!postCheck.status.ok()) {
        return postCheck.status;
    }

    for (const auto &op : plan.crtcOps) {
        for (const QString &outName : op.outputNames) {
            const OutputState *liveOut = postCheck.snapshot.findOutputByName(outName);
            if (!liveOut || !liveOut->active) {
                return ResultStatus::failure(
                    ErrorCode::VerificationMismatch,
                    QCoreApplication::translate(
                        "XRandRBackend",
                        "Verificação pós-aplicação falhou: saída '%1' não permaneceu ativa.")
                        .arg(outName));
            }
            if (liveOut->currentModeId != op.modeId) {
                return ResultStatus::failure(ErrorCode::VerificationMismatch,
                    QCoreApplication::translate("XRandRBackend", "Modo de vídeo divergente em %1.").arg(outName));
            }
            if (std::abs(liveOut->logicalRect.x() - op.targetLogicalRect.x()) > 2 ||
                std::abs(liveOut->logicalRect.y() - op.targetLogicalRect.y()) > 2 ||
                std::abs(liveOut->logicalRect.width() - op.targetLogicalRect.width()) > 2 ||
                std::abs(liveOut->logicalRect.height() - op.targetLogicalRect.height()) > 2) {
                return ResultStatus::failure(
                    ErrorCode::VerificationMismatch,
                    QCoreApplication::translate(
                        "XRandRBackend",
                        "Geometria real de '%1' (%2×%3+%4+%5) divergiu do plano (%6×%7+%8+%9).")
                        .arg(outName)
                        .arg(liveOut->logicalRect.width())
                        .arg(liveOut->logicalRect.height())
                        .arg(liveOut->logicalRect.x())
                        .arg(liveOut->logicalRect.y())
                        .arg(op.targetLogicalRect.width())
                        .arg(op.targetLogicalRect.height())
                        .arg(op.targetLogicalRect.x())
                        .arg(op.targetLogicalRect.y()));
            }
        }
    }

    return ResultStatus::success();
}

ResultStatus XRandRBackend::restoreSnapshot(const DisplaySnapshot &savedSnapshot) {
    const SnapshotReadResult live = readSnapshot(false);
    if (!live.status.ok()) {
        return live.status;
    }

    const PlanOutcome rollbackPlan = LayoutManager::buildSafeRollbackPlan(savedSnapshot, live.snapshot);
    if (!rollbackPlan.status.ok()) {
        return rollbackPlan.status;
    }

    return applyPlan(rollbackPlan.plan);
}

} // namespace dscale
