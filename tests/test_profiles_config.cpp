#include "core/ConfigManager.h"
#include "core/MonitorManager.h"
#include "core/ProfileManager.h"
#include "core/SingleInstanceIpc.h"

#include <QFile>
#include <QTemporaryDir>
#include <QtTest/QtTest>

using namespace dscale;

namespace {

DisplaySnapshot makeTestSnapshot() {
    DisplaySnapshot snap;
    snap.sessionKind = SessionKind::X11Native;
    snap.screenSize = {3448, 1044};

    OutputState hdmi;
    hdmi.outputId = 1;
    hdmi.name = QStringLiteral("HDMI-1");
    hdmi.connected = true;
    hdmi.active = true;
    hdmi.crtcId = 1;
    hdmi.physicalSize = {1600, 900};
    hdmi.currentTransform = Matrix3x3::fromScalePercent(90);
    hdmi.scaleInfo = ScaleMath::classifyMatrix(hdmi.currentTransform);
    hdmi.logicalRect = QRect(0, 6, 1778, 1000);
    hdmi.edid.present = true;
    hdmi.edid.vendorId = QStringLiteral("LEN");
    hdmi.edid.monitorName = QStringLiteral("LEN E2002bA");
    hdmi.edid.sha256Hash = QStringLiteral("abcd1234abcd1234abcd1234abcd1234");

    OutputState edp;
    edp.outputId = 2;
    edp.name = QStringLiteral("eDP-1");
    edp.connected = true;
    edp.active = true;
    edp.primary = true;
    edp.crtcId = 2;
    edp.physicalSize = {1920, 1200};
    edp.currentTransform = Matrix3x3::fromScalePercent(115);
    edp.scaleInfo = ScaleMath::classifyMatrix(edp.currentTransform);
    edp.logicalRect = QRect(1778, 0, 1670, 1044);
    edp.edid.present = true;
    edp.edid.vendorId = QStringLiteral("CMN");
    edp.edid.monitorName = QStringLiteral("N160JCE-ELL");
    edp.edid.sha256Hash = QStringLiteral("ef567890ef567890ef567890ef567890");

    snap.outputs = {hdmi, edp};
    MonitorManager::enrichInventory(snap);
    return snap;
}

} // namespace

class TestProfilesConfig : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void testConservativeDefaultsAndCorruptionRecovery() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString cfgDir = tmp.path() + QStringLiteral("/cfg");
        const QString autoDir = tmp.path() + QStringLiteral("/autostart");

        ConfigManager cfg(cfgDir, autoDir);
        QVERIFY(cfg.load().ok());
        // Conservative defaults required by 05-PERFIS-E-INTEGRACAO.md
        QVERIFY(!cfg.settings().startWithSession);
        QVERIFY(!cfg.settings().restoreLastConfirmedOnStartup);
        QVERIFY(!cfg.settings().autoApplyProfilesOnHotplug);
        QVERIFY(cfg.settings().promptOnNewTopology);

        // Enable autostart and verify .desktop generation & removal
        AppSettings s = cfg.settings();
        s.startWithSession = true;
        QVERIFY(cfg.save(s).ok());
        QVERIFY(cfg.isAutostartDesktopFilePresent());

        s.startWithSession = false;
        QVERIFY(cfg.save(s).ok());
        QVERIFY(!cfg.isAutostartDesktopFilePresent());

        // Write corrupted JSON and verify automatic backup + safe recovery
        QFile bad(cfg.settingsFilePath());
        QVERIFY(bad.open(QIODevice::WriteOnly));
        bad.write("{not valid json!!!");
        bad.close();

        ConfigManager cfgReload(cfgDir, autoDir);
        QVERIFY(cfgReload.load().ok());
        QVERIFY(cfgReload.recoveredFromCorruption());
        QVERIFY(!cfgReload.settings().autoApplyProfilesOnHotplug);
    }

    void testProfileCrudImportValidationAndMissingMonitors() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        ProfileManager pm(tmp.path());
        QVERIFY(pm.load().ok());

        // Suggested profiles present & NEVER autoApply by default
        QCOMPARE(pm.profiles().size(), size_t(4));
        for (const auto &p : pm.profiles()) {
            QVERIFY(!p.autoApplyOnMatchingTopology);
        }

        const DisplaySnapshot snap = makeTestSnapshot();
        const ScaleProfile *workstation = pm.findByName(QStringLiteral("Estação de trabalho"));
        QVERIFY(workstation != nullptr);
        const ProfileResolution wsRes = pm.resolveForSnapshot(*workstation, snap);
        QVERIFY(wsRes.status.ok());
        QCOMPARE(wsRes.targetScalesByOutputName.value(QStringLiteral("HDMI-1")), 90);
        QCOMPARE(wsRes.targetScalesByOutputName.value(QStringLiteral("eDP-1")), 115);

        // Save custom topology profile
        ScaleProfile custom = pm.buildProfileFromSnapshot(QStringLiteral("Meu Escritório"), snap);
        QString customId;
        QVERIFY(pm.upsertProfile(custom, &customId).ok());
        QVERIFY(pm.renameProfile(customId, QStringLiteral("Escritório Casa")).ok());

        QString dupId;
        QVERIFY(pm.duplicateProfile(customId, &dupId).ok());
        QVERIFY(pm.removeProfile(dupId).ok());

        // Export & import round-trip
        const QString exportPath = tmp.path() + QStringLiteral("/exported.json");
        QVERIFY(pm.exportProfileToFile(customId, exportPath).ok());
        QString importedId;
        QVERIFY(pm.importProfileFromFile(exportPath, &importedId).ok());
        QVERIFY(pm.findById(importedId) != nullptr);

        // Reject malicious / out-of-bounds imported profile JSON
        const QByteArray maliciousJson =
            R"({"name":"Evil","exec":"rm -rf /","entries":[{"role":"all","scalePercent":100}]})";
        ScaleProfile rejected;
        QCOMPARE(ProfileManager::validateImportedProfileJson(maliciousJson, &rejected).code,
                 ErrorCode::InvalidProfileSchema);

        const QByteArray outOfBoundsJson =
            R"({"name":"TooBig","entries":[{"role":"all","scalePercent":350}]})";
        QCOMPARE(ProfileManager::validateImportedProfileJson(outOfBoundsJson, &rejected).code,
                 ErrorCode::InvalidProfileSchema);

        // Simulate missing HDMI-1 monitor: must preserve eDP-1 and flag missing monitor
        DisplaySnapshot mobileSnap = snap;
        mobileSnap.outputs[0].connected = false;
        mobileSnap.outputs[0].active = false;
        MonitorManager::enrichInventory(mobileSnap);

        const ScaleProfile *savedOffice = pm.findById(customId);
        const ProfileResolution partialRes = pm.resolveForSnapshot(*savedOffice, mobileSnap);
        QVERIFY(partialRes.status.ok());
        QVERIFY(partialRes.topologyDiffers);
        QVERIFY(partialRes.requiresConfirmationPrompt);
        QCOMPARE(partialRes.missingMonitors.size(), 1);
        QCOMPARE(partialRes.targetScalesByOutputName.size(), 1);
        QCOMPARE(partialRes.targetScalesByOutputName.value(QStringLiteral("eDP-1")), 115);
    }

    void testLegacyPocNonDestructiveImportAndSingleInstanceIpc() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString fakePocPath = tmp.path() + QStringLiteral("/deepin-display-scale.json");
        {
            QFile pf(fakePocPath);
            QVERIFY(pf.open(QIODevice::WriteOnly));
            pf.write(R"({"HDMI-1": 90, "eDP-1": 115})");
            pf.close();
        }

        const LegacyPocInspection insp = ProfileManager::inspectLegacyPoc(fakePocPath);
        QVERIFY(insp.found);
        QVERIFY(insp.valid);
        QCOMPARE(insp.connectorScales.value(QStringLiteral("HDMI-1")), 90);
        QCOMPARE(insp.connectorScales.value(QStringLiteral("eDP-1")), 115);

        ProfileManager pm(tmp.path() + QStringLiteral("/cfg"));
        pm.load();
        QString pocProfileId;
        QVERIFY(pm.importLegacyPocProfile(makeTestSnapshot(), fakePocPath, &pocProfileId).ok());
        QVERIFY(QFile::exists(fakePocPath)); // Original PoC file untouched!

        // SingleInstanceIpc test
        const QString sockName = QStringLiteral("dscale-test-ipc-%1").arg(QCoreApplication::applicationPid());
        SingleInstanceIpc primary(sockName);
        QVERIFY(primary.startPrimaryServer([](const QJsonObject &req) {
            QJsonObject r;
            r[QStringLiteral("ok")] = true;
            r[QStringLiteral("echo")] = req[QStringLiteral("cmd")].toString();
            return r;
        }));

        SingleInstanceIpc secondary(sockName);
        QVERIFY(!secondary.startPrimaryServer(nullptr)); // Must detect primary is already running!

        bool delivered = false;
        QJsonObject req;
        req[QStringLiteral("cmd")] = QStringLiteral("status");
        const QJsonObject reply = SingleInstanceIpc::sendRequest(req, 1000, &delivered, sockName);
        QVERIFY(delivered);
        QCOMPARE(reply[QStringLiteral("echo")].toString(), QStringLiteral("status"));
    }
};

QTEST_MAIN(TestProfilesConfig)
#include "test_profiles_config.moc"
