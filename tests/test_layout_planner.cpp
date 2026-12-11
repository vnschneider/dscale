#include "core/LayoutManager.h"
#include "core/MonitorManager.h"

#include <QtTest/QtTest>

using namespace dscale;

namespace {

DisplaySnapshot makeReferenceSnapshot() {
    DisplaySnapshot snap;
    snap.sessionKind = SessionKind::X11Native;
    snap.displayName = QStringLiteral(":0");
    snap.randrMajor = 1;
    snap.randrMinor = 6;
    snap.screenSize = {3448, 1044};
    snap.minScreenSize = {320, 200};
    snap.maxScreenSize = {16384, 16384};

    OutputState hdmi;
    hdmi.outputId = 0x44;
    hdmi.name = QStringLiteral("HDMI-1");
    hdmi.connected = true;
    hdmi.active = true;
    hdmi.primary = false;
    hdmi.crtcId = 1;
    hdmi.currentModeId = 0x53b;
    hdmi.physicalSize = {1600, 900};
    hdmi.refreshHz = 60.0;
    hdmi.rotation = 1;
    hdmi.currentTransform = Matrix3x3::fromScalePercent(90);
    hdmi.scaleInfo = ScaleMath::classifyMatrix(hdmi.currentTransform);
    hdmi.logicalRect = QRect(0, 6, 1778, 1000);
    hdmi.edid.present = true;
    hdmi.edid.sha256Hash = QStringLiteral("aaaa1111bbbb2222cccc3333dddd4444");

    OutputState edp;
    edp.outputId = 0x43;
    edp.name = QStringLiteral("eDP-1");
    edp.connected = true;
    edp.active = true;
    edp.primary = true;
    edp.crtcId = 0;
    edp.currentModeId = 0x46;
    edp.physicalSize = {1920, 1200};
    edp.refreshHz = 60.0;
    edp.rotation = 1;
    edp.currentTransform = Matrix3x3::fromScalePercent(115);
    edp.scaleInfo = ScaleMath::classifyMatrix(edp.currentTransform);
    edp.logicalRect = QRect(1778, 0, 1670, 1044);
    edp.edid.present = true;
    edp.edid.sha256Hash = QStringLiteral("ffff9999eeee8888dddd7777cccc6666");

    snap.outputs = {edp, hdmi};
    MonitorManager::enrichInventory(snap);
    return snap;
}

} // namespace

class TestLayoutPlanner : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void testReference90And115PreservesExactGeometryAndOffset() {
        const DisplaySnapshot snap = makeReferenceSnapshot();
        QMap<QString, int> req;
        req[QStringLiteral("HDMI-1")] = 90;
        req[QStringLiteral("eDP-1")] = 115;

        const PlanOutcome res = LayoutManager::buildScalePlan(snap, req);
        QVERIFY2(res.status.ok(), qPrintable(res.status.message));
        QCOMPARE(res.plan.targetScreenSize, QSize(3448, 1044));
        QCOMPARE(res.plan.crtcOps.size(), size_t(2));

        for (const auto &op : res.plan.crtcOps) {
            if (op.outputNames.contains(QStringLiteral("HDMI-1"))) {
                QCOMPARE(op.targetLogicalRect, QRect(0, 6, 1778, 1000));
            } else {
                QCOMPARE(op.targetLogicalRect, QRect(1778, 0, 1670, 1044));
            }
        }
    }

    void testVerticalLayoutIsNotForcedHorizontal() {
        DisplaySnapshot snap = makeReferenceSnapshot();
        // Place HDMI-1 above eDP-1 vertically
        snap.outputs[1].logicalRect = QRect(0, 0, 1600, 900);
        snap.outputs[1].currentTransform = Matrix3x3::identity();
        snap.outputs[1].scaleInfo = ScaleMath::classifyMatrix(snap.outputs[1].currentTransform);
        snap.outputs[0].logicalRect = QRect(0, 900, 1920, 1200);
        snap.outputs[0].currentTransform = Matrix3x3::identity();
        snap.outputs[0].scaleInfo = ScaleMath::classifyMatrix(snap.outputs[0].currentTransform);
        snap.screenSize = {1920, 2100};
        MonitorManager::enrichInventory(snap);

        QMap<QString, int> req;
        req[QStringLiteral("HDMI-1")] = 80; // 1600x900 @ 80% -> 2000x1125
        req[QStringLiteral("eDP-1")] = 100; // 1920x1200

        const PlanOutcome res = LayoutManager::buildScalePlan(snap, req);
        QVERIFY2(res.status.ok(), qPrintable(res.status.message));

        QRect hdmiRect, edpRect;
        for (const auto &op : res.plan.crtcOps) {
            if (op.outputNames.contains(QStringLiteral("HDMI-1"))) hdmiRect = op.targetLogicalRect;
            if (op.outputNames.contains(QStringLiteral("eDP-1"))) edpRect = op.targetLogicalRect;
        }
        QCOMPARE(hdmiRect, QRect(0, 0, 2000, 1125));
        QCOMPARE(edpRect, QRect(0, 1125, 1920, 1200));
        QCOMPARE(res.plan.targetScreenSize, QSize(2000, 2325));
    }

    void testThreeMonitorsNegativeCoordsAndInactivePreserved() {
        DisplaySnapshot snap = makeReferenceSnapshot();
        // Shift initial rects to negative coords and add a 3rd active monitor + 4th inactive
        snap.outputs[1].logicalRect = QRect(-1600, 0, 1600, 900);
        snap.outputs[1].currentTransform = Matrix3x3::identity();
        snap.outputs[0].logicalRect = QRect(0, 0, 1920, 1200);
        snap.outputs[0].currentTransform = Matrix3x3::identity();

        OutputState dp1 = snap.outputs[1];
        dp1.outputId = 0x45;
        dp1.name = QStringLiteral("DP-1");
        dp1.crtcId = 2;
        dp1.logicalRect = QRect(1920, 0, 2560, 1440);
        dp1.physicalSize = {2560, 1440};
        dp1.edid.sha256Hash = QStringLiteral("33333333333333333333333333333333");

        OutputState dp2;
        dp2.outputId = 0x46;
        dp2.name = QStringLiteral("DP-2");
        dp2.connected = true;
        dp2.active = false; // Connected but disabled by user!

        snap.outputs.push_back(dp1);
        snap.outputs.push_back(dp2);
        MonitorManager::enrichInventory(snap);

        QMap<QString, int> req;
        req[QStringLiteral("DP-1")] = 125; // 2560x1440 -> 2048x1152

        const PlanOutcome res = LayoutManager::buildScalePlan(snap, req);
        QVERIFY2(res.status.ok(), qPrintable(res.status.message));
        // Only 3 active CRTCs touched; DP-2 remains untouched!
        QCOMPARE(res.plan.crtcOps.size(), size_t(3));
        for (const auto &op : res.plan.crtcOps) {
            QVERIFY(!op.outputNames.contains(QStringLiteral("DP-2")));
            QVERIFY(op.targetLogicalRect.x() >= 0);
            QVERIFY(op.targetLogicalRect.y() >= 0);
        }

        // Modifying disabled DP-2 directly is rejected
        QMap<QString, int> badReq;
        badReq[QStringLiteral("DP-2")] = 110;
        const PlanOutcome badRes = LayoutManager::buildScalePlan(snap, badReq);
        QCOMPARE(badRes.status.code, ErrorCode::OutputInactiveOrDisconnected);
    }

    void testMirrorBlockingFramebufferLimitsAndWaylandRefusal() {
        // 1. Shared CRTC mirror blocked
        DisplaySnapshot mirrored = makeReferenceSnapshot();
        mirrored.outputs[0].crtcId = 1;
        mirrored.outputs[1].crtcId = 1;
        MonitorManager::enrichInventory(mirrored);

        QMap<QString, int> req;
        req[QStringLiteral("eDP-1")] = 125;
        QCOMPARE(LayoutManager::buildScalePlan(mirrored, req).status.code,
                 ErrorCode::MirroredOutputUnsupported);

        // 2. Framebuffer max limit exceeded
        DisplaySnapshot smallMax = makeReferenceSnapshot();
        smallMax.maxScreenSize = {3500, 1200};
        req.clear();
        req[QStringLiteral("HDMI-1")] = 80; // 2000 + 1670 = 3670 > 3500
        QCOMPARE(LayoutManager::buildScalePlan(smallMax, req).status.code,
                 ErrorCode::FramebufferLimitExceeded);

        // 3. XWayland write refused
        DisplaySnapshot xwayland = makeReferenceSnapshot();
        xwayland.sessionKind = SessionKind::XWayland;
        QCOMPARE(LayoutManager::buildScalePlan(xwayland, req).status.code,
                 ErrorCode::NotX11Session);
    }
};

QTEST_MAIN(TestLayoutPlanner)
#include "test_layout_planner.moc"
