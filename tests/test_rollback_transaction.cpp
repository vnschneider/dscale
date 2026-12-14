#include "backend/MockDisplayBackend.h"
#include "core/EventWatcher.h"
#include "core/MonitorManager.h"
#include "core/RollbackManager.h"

#include <QElapsedTimer>
#include <QProcess>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest/QtTest>

using namespace dscale;

namespace {

DisplaySnapshot buildInitialMockSnapshot() {
    DisplaySnapshot snap;
    snap.sessionKind = SessionKind::X11Native;
    snap.displayName = QStringLiteral(":99");
    snap.randrMajor = 1;
    snap.randrMinor = 6;
    snap.screenSize = {3520, 1200};
    snap.minScreenSize = {320, 200};
    snap.maxScreenSize = {16384, 16384};

    OutputState hdmi;
    hdmi.outputId = 10;
    hdmi.name = QStringLiteral("HDMI-1");
    hdmi.connected = true;
    hdmi.active = true;
    hdmi.crtcId = 1;
    hdmi.currentModeId = 101;
    hdmi.physicalSize = {1600, 900};
    hdmi.refreshHz = 60.0;
    hdmi.rotation = 1;
    hdmi.currentTransform = Matrix3x3::identity();
    hdmi.scaleInfo = ScaleMath::classifyMatrix(hdmi.currentTransform);
    hdmi.logicalRect = QRect(0, 6, 1600, 900);
    hdmi.edid.present = true;
    hdmi.edid.sha256Hash = QStringLiteral("11112222333344445555666677778888");

    OutputState edp;
    edp.outputId = 11;
    edp.name = QStringLiteral("eDP-1");
    edp.connected = true;
    edp.active = true;
    edp.primary = true;
    edp.crtcId = 2;
    edp.currentModeId = 102;
    edp.physicalSize = {1920, 1200};
    edp.refreshHz = 60.0;
    edp.rotation = 1;
    edp.currentTransform = Matrix3x3::identity();
    edp.scaleInfo = ScaleMath::classifyMatrix(edp.currentTransform);
    edp.logicalRect = QRect(1600, 0, 1920, 1200);
    edp.edid.present = true;
    edp.edid.sha256Hash = QStringLiteral("99990000aaaabbbbccccddddeeeeffff");

    snap.outputs = {hdmi, edp};
    MonitorManager::enrichInventory(snap);
    return snap;
}

} // namespace

class TestRollbackTransaction : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void testConfirmAndExplicitRevertWithRealWatchdog() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString mockStateFile = tmp.path() + QStringLiteral("/mock_display.json");

        MockDisplayBackend backend(buildInitialMockSnapshot(), mockStateFile);
        EventWatcher watcher(&backend, 30);
        watcher.start();

        RollbackManager rb(&backend, &watcher);
        rb.setStateDir(tmp.path() + QStringLiteral("/state"));
        rb.setMockStateFileForWatchdog(mockStateFile);

        // 1. Apply 90% / 115%, reject/revert -> must return to 100% / 100%
        QMap<QString, int> target;
        target[QStringLiteral("HDMI-1")] = 90;
        target[QStringLiteral("eDP-1")] = 115;

        const ResultStatus startRes = rb.beginScaleTransaction(target, 10);
        QVERIFY2(startRes.ok(), qPrintable(startRes.message));
        QVERIFY(rb.isTransactionActive());

        // Concurrent transaction must be blocked
        QCOMPARE(rb.beginScaleTransaction(target, 10).code, ErrorCode::TransactionInProgress);

        // Verify mock state changed to 90% / 115%
        const auto midSnap = backend.readSnapshot().snapshot;
        QCOMPARE(midSnap.findOutputByName(QStringLiteral("HDMI-1"))->scaleInfo.scalePercent, 90);
        QCOMPARE(midSnap.findOutputByName(QStringLiteral("eDP-1"))->scaleInfo.scalePercent, 115);

        // Explicit revert
        QVERIFY(rb.revertTransaction().ok());
        QVERIFY(!rb.isTransactionActive());

        const auto revSnap = backend.readSnapshot().snapshot;
        QCOMPARE(revSnap.findOutputByName(QStringLiteral("HDMI-1"))->scaleInfo.scalePercent, 100);
        QCOMPARE(revSnap.findOutputByName(QStringLiteral("eDP-1"))->scaleInfo.scalePercent, 100);
        QCOMPARE(revSnap.screenSize, QSize(3520, 1200));

        // 2. Apply 90% / 115% and CONFIRM -> must stay 90% / 115%
        QVERIFY(rb.beginScaleTransaction(target, 10).ok());
        QVERIFY(rb.confirmTransaction().ok());
        QVERIFY(!rb.isTransactionActive());

        const auto confSnap = backend.readSnapshot().snapshot;
        QCOMPARE(confSnap.findOutputByName(QStringLiteral("HDMI-1"))->scaleInfo.scalePercent, 90);
        QCOMPARE(confSnap.findOutputByName(QStringLiteral("eDP-1"))->scaleInfo.scalePercent, 115);
        QCOMPARE(confSnap.screenSize, QSize(3448, 1044));
    }

    void testTimeoutTriggersAutomaticRollback() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString mockStateFile = tmp.path() + QStringLiteral("/mock_timeout.json");

        MockDisplayBackend backend(buildInitialMockSnapshot(), mockStateFile);
        RollbackManager rb(&backend, nullptr);
        rb.setStateDir(tmp.path() + QStringLiteral("/state"));
        rb.setMockStateFileForWatchdog(mockStateFile);

        QSignalSpy revertedSpy(&rb, &RollbackManager::transactionReverted);

        QMap<QString, int> target;
        target[QStringLiteral("HDMI-1")] = 85;
        target[QStringLiteral("eDP-1")] = 125;

        // Use 1-second confirmation timeout
        const auto original = backend.readSnapshot().snapshot;
        LayoutDraft layout{original.topologySignature(), {{"HDMI-1", "eDP-1", Qt::RightEdge}}};
        QVERIFY(rb.beginScaleTransaction(target, 1, true, layout).ok());
        QCOMPARE(backend.readSnapshot().snapshot.findOutputByName("eDP-1")->logicalRect.x(), 0);
        QCOMPARE(backend.readSnapshot().snapshot.findOutputByName(QStringLiteral("eDP-1"))
                     ->scaleInfo.scalePercent,
                 125);

        QTRY_COMPARE_WITH_TIMEOUT(revertedSpy.count(), 1, 3500);
        QVERIFY(!rb.isTransactionActive());

        const auto restored = backend.readSnapshot().snapshot;
        for (const auto &o : original.outputs)
            QCOMPARE(restored.findOutputByName(o.name)->logicalRect, o.logicalRect);
        QCOMPARE(restored.findOutputByName(QStringLiteral("HDMI-1"))->scaleInfo.scalePercent, 100);
        QCOMPARE(restored.findOutputByName(QStringLiteral("eDP-1"))->scaleInfo.scalePercent, 100);
    }

    void testParentAbruptCrashOrDestructionTriggersWatchdogRollback() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString mockStateFile = tmp.path() + QStringLiteral("/mock_crash.json");
        MockDisplayBackend::saveStateFile(mockStateFile, buildInitialMockSnapshot());

        {
            // Simulate GUI scope destroyed abruptly while transaction is still unconfirmed!
            MockDisplayBackend scopedBackend(buildInitialMockSnapshot(), mockStateFile);
            RollbackManager scopedRb(&scopedBackend, nullptr);
            scopedRb.setStateDir(tmp.path() + QStringLiteral("/state"));
            scopedRb.setMockStateFileForWatchdog(mockStateFile);

            QMap<QString, int> target;
            target[QStringLiteral("HDMI-1")] = 90;
            target[QStringLiteral("eDP-1")] = 150;
            QVERIFY(scopedRb.beginScaleTransaction(target, 15).ok());
            QCOMPARE(MockDisplayBackend::loadStateFile(mockStateFile)
                         .findOutputByName(QStringLiteral("eDP-1"))
                         ->scaleInfo.scalePercent,
                     150);
            // Scope exits WITHOUT calling confirmTransaction() -> socket closes -> watchdog reverts!
        }

        const DisplaySnapshot afterCrash = MockDisplayBackend::loadStateFile(mockStateFile);
        QCOMPARE(afterCrash.findOutputByName(QStringLiteral("HDMI-1"))->scaleInfo.scalePercent, 100);
        QCOMPARE(afterCrash.findOutputByName(QStringLiteral("eDP-1"))->scaleInfo.scalePercent, 100);
    }

    void testPartialFailureAndHotplugDuringConfirmation() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString mockStateFile = tmp.path() + QStringLiteral("/mock_partial.json");

        auto snapshot = buildInitialMockSnapshot();
        auto &panel = snapshot.outputs.back();
        panel.modes = {{panel.currentModeId, 1920, 1200, 60}, {110, 1920, 1200, 48}};
        MockDisplayBackend backend(snapshot, mockStateFile);
        EventWatcher watcher(&backend, 25);
        watcher.start();

        RollbackManager rb(&backend, &watcher);
        rb.setStateDir(tmp.path() + QStringLiteral("/state"));
        rb.setMockStateFileForWatchdog(mockStateFile);

        // 1. Partial failure on 2nd CRTC must roll back 1st CRTC automatically
        backend.setFailOnCrtcIndex(1);
        QMap<QString, int> target;
        target[QStringLiteral("HDMI-1")] = 90;
        target[QStringLiteral("eDP-1")] = 125;

        const auto original = backend.readSnapshot().snapshot;
        LayoutDraft layout{original.topologySignature(), {{"HDMI-1", "eDP-1", Qt::RightEdge}}};
        const ResultStatus failRes = rb.beginScaleTransaction(target, 10, true, layout);
        QCOMPARE(failRes.code, ErrorCode::ApplyFailed);
        for (const auto &o : original.outputs)
            QCOMPARE(backend.readSnapshot().snapshot.findOutputByName(o.name)->logicalRect, o.logicalRect);
        QVERIFY(!rb.isTransactionActive());
        QCOMPARE(backend.readSnapshot().snapshot.findOutputByName(QStringLiteral("HDMI-1"))
                     ->scaleInfo.scalePercent,
                 100);

        // 2. Hotplug mid-confirmation: unplug HDMI-1 while waiting for confirmation
        backend.setFailOnCrtcIndex(-1);
        QSignalSpy revertedSpy(&rb, &RollbackManager::transactionReverted);
        layout.modes.insert(panel.name, 110);
        QVERIFY(rb.beginScaleTransaction(target, 15, true, layout).ok());
        QVERIFY(rb.isTransactionActive());

        DisplaySnapshot unplugged = backend.readSnapshot().snapshot;
        QCOMPARE(unplugged.findOutputByName(panel.name)->refreshHz, 48.);
        for (auto &o : unplugged.outputs) {
            if (o.name == QStringLiteral("HDMI-1")) {
                o.connected = false;
                o.active = false;
                o.crtcId = 0;
            } else {
                o.logicalRect = QRect(0, 0, 1670, 1044);
            }
        }
        unplugged.screenSize = {1670, 1044};
        backend.setSnapshot(unplugged, true);

        QTRY_COMPARE_WITH_TIMEOUT(revertedSpy.count(), 1, 2000);
        QVERIFY(!rb.isTransactionActive());

        const DisplaySnapshot safeAfterHotplug = backend.readSnapshot().snapshot;
        QCOMPARE(safeAfterHotplug.findOutputByName(panel.name)->currentModeId, panel.currentModeId);
        QCOMPARE(safeAfterHotplug.findOutputByName(panel.name)->refreshHz, 60.);
        // Remaining active screen eDP-1 restored to 100%, disconnected HDMI-1 stays untouched/off
        QVERIFY(!safeAfterHotplug.findOutputByName(QStringLiteral("HDMI-1"))->active);
        QVERIFY(safeAfterHotplug.findOutputByName(QStringLiteral("eDP-1"))->active);
        QCOMPARE(safeAfterHotplug.findOutputByName(QStringLiteral("eDP-1"))->scaleInfo.scalePercent,
                 100);
    }
};

QTEST_MAIN(TestRollbackTransaction)
#include "test_rollback_transaction.moc"
