#include "core/EdidParser.h"
#include "core/MonitorManager.h"
#include "core/Types.h"

#include <QtTest/QtTest>

using namespace dscale;

class TestMathEdid : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void testPercentRoundTrip80To200() {
        for (int pct = kMinScalePercent; pct <= kMaxScalePercent; ++pct) {
            const Matrix3x3 m = Matrix3x3::fromScalePercent(pct);
            const ScaleClassification cls = ScaleMath::classifyMatrix(m);
            QCOMPARE(cls.kind, ScaleKind::UniformPercent);
            QCOMPARE(cls.scalePercent, pct);
        }
    }

    void testHardwareObservedMatrices() {
        // Real eDP-1 matrix observed on ASUS VivoBook (115% -> 0.869553)
        int32_t edpFixed[3][3] = {
            {ScaleMath::doubleToFixed(0.869553), 0, 0},
            {0, ScaleMath::doubleToFixed(0.869553), 0},
            {0, 0, 65536},
        };
        const Matrix3x3 edpMat = Matrix3x3::fromFixed(edpFixed);
        const ScaleClassification edpCls = ScaleMath::classifyMatrix(edpMat);
        QCOMPARE(edpCls.kind, ScaleKind::UniformPercent);
        QCOMPARE(edpCls.scalePercent, 115);

        const QSize edpLogical = ScaleMath::computeLogicalSize({1920, 1200}, 1, edpMat);
        QCOMPARE(edpLogical, QSize(1670, 1044));

        // Real HDMI-1 matrix observed on Lenovo E2002bA (90% -> 1.111099)
        int32_t hdmiFixed[3][3] = {
            {ScaleMath::doubleToFixed(1.111099), 0, 0},
            {0, ScaleMath::doubleToFixed(1.111099), 0},
            {0, 0, 65536},
        };
        const Matrix3x3 hdmiMat = Matrix3x3::fromFixed(hdmiFixed);
        const ScaleClassification hdmiCls = ScaleMath::classifyMatrix(hdmiMat);
        QCOMPARE(hdmiCls.kind, ScaleKind::UniformPercent);
        QCOMPARE(hdmiCls.scalePercent, 90);

        const QSize hdmiLogical = ScaleMath::computeLogicalSize({1600, 900}, 1, hdmiMat);
        QCOMPARE(hdmiLogical, QSize(1778, 1000));
    }

    void testCustomShearAndNonUniformMatrices() {
        // Anisotropic X != Y
        int32_t nonUniform[3][3] = {
            {65536, 0, 0},
            {0, ScaleMath::doubleToFixed(0.8), 0},
            {0, 0, 65536},
        };
        QCOMPARE(ScaleMath::classifyMatrix(Matrix3x3::fromFixed(nonUniform)).kind,
                 ScaleKind::CustomMatrix);

        // Shear
        int32_t shear[3][3] = {
            {65536, ScaleMath::doubleToFixed(0.12), 0},
            {0, 65536, 0},
            {0, 0, 65536},
        };
        QCOMPARE(ScaleMath::classifyMatrix(Matrix3x3::fromFixed(shear)).kind,
                 ScaleKind::CustomMatrix);

        // Perspective
        int32_t persp[3][3] = {
            {65536, 0, 0},
            {0, 65536, 0},
            {ScaleMath::doubleToFixed(0.01), 0, 65536},
        };
        QCOMPARE(ScaleMath::classifyMatrix(Matrix3x3::fromFixed(persp)).kind,
                 ScaleKind::CustomMatrix);
    }

    void testRotationSwapsPhysicalAxes() {
        const Matrix3x3 m125 = Matrix3x3::fromScalePercent(125); // factor 0.8
        // RR_Rotate_90 == 2: 1920x1200 becomes 1200x1920 physical -> 960x1536 logical
        const QSize rot90 = ScaleMath::computeLogicalSize({1920, 1200}, 2, m125);
        QCOMPARE(rot90, QSize(960, 1536));

        // RR_Rotate_180 == 4: 1920x1200 stays 1920x1200 -> 1536x960 logical
        const QSize rot180 = ScaleMath::computeLogicalSize({1920, 1200}, 4, m125);
        QCOMPARE(rot180, QSize(1536, 960));
    }

    void testRealHardwareEdidParsingAndSanitization() {
        // Real eDP-1 EDID from Phase 0 audit (Innolux/CMN N160JCE-ELL via 0xFE descriptor)
        const QString edpHex = QStringLiteral(
            "00ffffffffffff000dae181600000000"
            "14200104a52216780328659759548e27"
            "1e505400000001010101010101010101"
            "0101010101016d3d80a070b03c402e1e"
            "a60058d710000018243180a070b03c40"
            "2e1ea60058d710000018000000fd0028"
            "3c4b4b10010a202020202020000000fe"
            "004e3136304a43452d454c4c0a20016f");
        const EdidInfo edp = EdidParser::parseHex(edpHex);
        QVERIFY(edp.present);
        QCOMPARE(edp.vendorId, QStringLiteral("CMN"));
        QCOMPARE(edp.monitorName, QStringLiteral("N160JCE-ELL"));
        QVERIFY(!edp.sha256Hash.isEmpty());

        // Real HDMI-1 EDID from Phase 0 audit (Lenovo LEN E2002bA via 0xFC + serial 0xFF)
        const QString hdmiHex = QStringLiteral(
            "00ffffffffffff0030aebb6001010101"
            "121f0103802b18782ae8f5a2564fa128"
            "105054bdee00a9c09500950f01010101"
            "010101010101302a40c8608464301850"
            "1300b0f01000001e000000ff00445330"
            "30303030310a20202020000000fd0032"
            "4b1e5311000a202020202020000000fc"
            "004c454e20453230303262410a200067");
        const EdidInfo hdmi = EdidParser::parseHex(hdmiHex);
        QVERIFY(hdmi.present);
        QCOMPARE(hdmi.vendorId, QStringLiteral("LEN"));
        QCOMPARE(hdmi.monitorName, QStringLiteral("LEN E2002bA"));
        QCOMPARE(hdmi.serialString, QStringLiteral("DS000001"));

        // Sanitized JSON (default) must NOT expose serialString or full sha256Hash
        const QJsonObject sanitized = hdmi.toJson(false);
        QVERIFY(!sanitized.contains(QStringLiteral("serialString")));
        QVERIFY(!sanitized.contains(QStringLiteral("sha256Hash")));
        QVERIFY(sanitized.contains(QStringLiteral("edidFingerprint")));

        // Duplicate EDID ambiguity detection
        DisplaySnapshot snap;
        snap.sessionKind = SessionKind::X11Native;
        OutputState m1;
        m1.name = QStringLiteral("HDMI-1");
        m1.connected = true;
        m1.active = true;
        m1.crtcId = 1;
        m1.logicalRect = QRect(0, 0, 1600, 900);
        m1.edid = hdmi;

        OutputState m2 = m1;
        m2.name = QStringLiteral("DP-1");
        m2.crtcId = 2;
        m2.logicalRect = QRect(1600, 0, 1600, 900);

        snap.outputs = {m1, m2};
        MonitorManager::enrichInventory(snap);
        QVERIFY(snap.outputs[0].duplicateEdidAmbiguous);
        QVERIFY(snap.outputs[1].duplicateEdidAmbiguous);
        QVERIFY(snap.outputs[0].persistentMonitorId != snap.outputs[1].persistentMonitorId);
    }
};

QTEST_MAIN(TestMathEdid)
#include "test_math_edid.moc"
