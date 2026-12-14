#include "backend/MockDisplayBackend.h"
#include "core/ConfigManager.h"
#include "core/MonitorManager.h"
#include "core/ProfileManager.h"
#include "ui/ConfirmScaleDialog.h"
#include "ui/DdcBrightnessWidget.h"
#include "ui/GlobalShortcut.h"
#include "ui/UpdateNotice.h"
#include "ui/InstalledUpdate.h"
#include "ui/SettingsDialog.h"
#include <QSaveFile>
#include <QTcpServer>
#include <QTcpSocket>
#include "ui/MainWindow.h"

#include <DApplication>
#include <DGuiApplicationHelper>
#include <QFile>
#include <QCryptographicHash>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QKeyEvent>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest/QtTest>

DGUI_USE_NAMESPACE
DWIDGET_USE_NAMESPACE
using namespace dscale;

namespace {

DisplaySnapshot buildUiMockSnapshot() {
    DisplaySnapshot snap;
    snap.sessionKind = SessionKind::X11Native;
    snap.displayName = QStringLiteral(":99");
    snap.randrMajor = 1;
    snap.randrMinor = 6;
    snap.screenSize = {3448, 1044};
    snap.deepinGlobalScale = 1.0;

    OutputState hdmi;
    hdmi.outputId = 1;
    hdmi.name = QStringLiteral("HDMI-1");
    hdmi.connected = true;
    hdmi.active = true;
    hdmi.crtcId = 1;
    hdmi.physicalSize = {1600, 900};
    hdmi.refreshHz = 60.0;
    hdmi.mmWidth = 432;
    hdmi.mmHeight = 240;
    hdmi.currentTransform = Matrix3x3::fromScalePercent(90);
    hdmi.scaleInfo = ScaleMath::classifyMatrix(hdmi.currentTransform);
    hdmi.logicalRect = QRect(0, 6, 1778, 1000);
    hdmi.edid.present = true;
    hdmi.edid.vendorId = QStringLiteral("LEN");
    hdmi.edid.monitorName = QStringLiteral("LEN E2002bA");
    hdmi.edid.sha256Hash = QStringLiteral("10101010101010101010101010101010");

    OutputState edp;
    edp.outputId = 2;
    edp.name = QStringLiteral("eDP-1");
    edp.connected = true;
    edp.active = true;
    edp.primary = true;
    edp.crtcId = 2;
    edp.physicalSize = {1920, 1200};
    edp.refreshHz = 60.0;
    edp.mmWidth = 344;
    edp.mmHeight = 215;
    edp.currentTransform = Matrix3x3::fromScalePercent(115);
    edp.scaleInfo = ScaleMath::classifyMatrix(edp.currentTransform);
    edp.logicalRect = QRect(1778, 0, 1670, 1044);
    edp.edid.present = true;
    edp.edid.vendorId = QStringLiteral("CMN");
    edp.edid.monitorName = QStringLiteral("N160JCE-ELL");
    edp.edid.sha256Hash = QStringLiteral("20202020202020202020202020202020");

    snap.outputs = {hdmi, edp};
    MonitorManager::enrichInventory(snap);
    return snap;
}

} // namespace

class TestUiDesktop : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void testInstalledUpdateWaitsForConfiguredPackage() {
        if (!QFileInfo::exists("/usr/bin/dpkg-query")) QSKIP("Requires dpkg-query");
        QTemporaryDir database;
        QVERIFY(database.isValid());
        const auto writeStatus = [&database](const QByteArray &status, const QByteArray &version) {
            QSaveFile file(database.filePath("status"));
            const auto data = "Package: dscale\nStatus: install ok " + status + "\nArchitecture: amd64\nVersion: " +
                              version + "\nDescription: Test package\n\n";
            return file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.commit();
        };
        QVERIFY(writeStatus("installed", "0.1.2-1"));
        InstalledUpdate installation(database.path());
        QSignalSpy ready(&installation, &InstalledUpdate::installed);
        QVERIFY(installation.watchVersion("0.1.3-1"));
        QTest::qWait(400);
        QCOMPARE(ready.count(), 0);
        QVERIFY(writeStatus("unpacked", "0.1.3-1"));
        QTest::qWait(400);
        QCOMPARE(ready.count(), 0);
        QVERIFY(writeStatus("installed", "0.1.3-1"));
        QTRY_COMPARE(ready.count(), 1);
        QVERIFY(writeStatus("installed", "0.1.3-1"));
        QTest::qWait(400);
        QCOMPARE(ready.count(), 1);
    }

    void testUpdateBannerReportsOnlyNewStableReleases() {
        QFETCH(QByteArray, release);
        QFETCH(bool, available);
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        bool requested = false;
        connect(&server, &QTcpServer::newConnection, &server, [&] {
            auto *socket = server.nextPendingConnection();
            connect(socket, &QTcpSocket::readyRead, socket, [&, socket] {
                if (!socket->peek(socket->bytesAvailable()).contains("\r\n\r\n")) return;
                socket->readAll();
                requested = true;
                socket->write("HTTP/1.1 200 OK\r\nConnection: close\r\n"
                              "Content-Type: application/json\r\nContent-Length: " +
                              QByteArray::number(release.size()) + "\r\n\r\n" + release);
                socket->disconnectFromHost();
            });
        });
        QCoreApplication::setApplicationVersion("0.1.0");
        QMainWindow window;
        window.setCentralWidget(new QWidget);
        dscale::UpdateNotice notice(&window, QUrl(QStringLiteral("http://127.0.0.1:%1/").arg(server.serverPort())));
        window.show();
        QPushButton *update = nullptr;
        for (auto *button : window.findChildren<QPushButton *>()) {
            if (button->text() == QStringLiteral("Atualizar agora")) update = button;
        }
        QVERIFY(update);
        QVERIFY(!update->isVisible());
        notice.setAutomaticChecks(true);
        notice.setAutomaticChecks(false);
        QTest::qWait(1550);
        QVERIFY(!requested);
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        ConfigManager cfg(tmp.filePath("cfg"), tmp.filePath("autostart"));
        ProfileManager profiles(tmp.filePath("cfg"));
        SettingsDialog settings(&cfg, &profiles, buildUiMockSnapshot(), false, &window, &notice);
        QPushButton *manual = nullptr;
        for (auto *button : settings.findChildren<QPushButton *>()) {
            if (button->text() == QStringLiteral("Procurar atualizações agora")) manual = button;
        }
        QVERIFY(manual);
        manual->click();
        QTRY_VERIFY(requested);
        QTRY_VERIFY(!notice.isChecking());
        QVERIFY(!notice.checkStatus().isEmpty());
        if (available) {
            QTRY_VERIFY(update->isVisible());
        } else {
            QVERIFY(!update->isVisible());
        }
    }

    void testUpdateBannerReportsOnlyNewStableReleases_data() {
        QTest::addColumn<QByteArray>("release");
        QTest::addColumn<bool>("available");
        QTest::newRow("new stable") << QByteArray(R"({"tag_name":"v0.2.0"})") << true;
        QTest::newRow("same version") << QByteArray(R"({"tag_name":"v0.1.0"})") << false;
        QTest::newRow("prerelease") << QByteArray(R"({"tag_name":"v0.2.0","prerelease":true})") << false;
        QTest::newRow("invalid") << QByteArray("not a release") << false;
    }

    void testGlobalShortcutRegistration() {
        if (QGuiApplication::platformName() != "xcb") QSKIP("Requires X11");
        GlobalShortcut first, second;
        QVERIFY(first.setEnabled(true).isEmpty());
        QVERIFY(!second.setEnabled(true).isEmpty());
        QVERIFY(first.setEnabled(false).isEmpty());
        QTRY_VERIFY(second.setEnabled(true).isEmpty());
    }

    void testGlobalShortcutRaisesHiddenWindow() {
        if (!qEnvironmentVariableIsSet("DSCALE_SHORTCUT_TEST_XVFB")) QSKIP("Requires isolated Xvfb");
        QTemporaryDir tmp;
        ConfigManager cfg(tmp.filePath("cfg"), tmp.filePath("autostart"));
        AppSettings settings = cfg.settings();
        settings.globalShortcutEnabled = true;
        QVERIFY(cfg.save(settings).ok());
        ProfileManager profiles(tmp.filePath("cfg"));
        MockDisplayBackend backend(buildUiMockSnapshot());
        MainWindow win(&backend, &cfg, &profiles, false);
        win.show();
        win.hide();
        QCOMPARE(QProcess::execute("xdotool", {"key", "ctrl+shift+F12"}), 0);
        QTRY_VERIFY(win.isVisible());
        QVERIFY(!win.rollbackManager()->isTransactionActive());
    }

    void testBrightnessUsesSelectedBusAndVerifiesWrites() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QDir root(tmp.path());
        QVERIFY(root.mkpath("drm/card0-HDMI-A-1"));
        QVERIFY(root.mkpath("dev"));
        const auto put = [&](const QString &file, const QByteArray &bytes) {
            QFile f(root.filePath(file));
            return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size();
        };
        const QString port = QStringLiteral("drm/card0-HDMI-A-1/");
        QVERIFY(put(port + "status", "connected\n"));
        QVERIFY(put(port + "edid", "test-external-monitor"));
        QVERIFY(put("dev/i2c-9", {}));
        QVERIFY(QFile::link(root.filePath("dev/i2c-9"), root.filePath(port + "ddc")));
        QVERIFY(put("value", "40"));
        QVERIFY(put("ddcutil", R"SH(#!/bin/sh
cd "$(dirname "$0")" || exit 1
echo "$*" >> calls
test "$1 $2 $3" = '--terse --bus 9' && test "$5" = 10 || exit 1
case "$4" in
    getvcp) echo "VCP 10 C $(cat value) 200" ;;
    setvcp) echo "$6" > value ;;
    *) exit 1 ;;
esac
)SH"));
        QVERIFY(QFile::setPermissions(root.filePath("ddcutil"), QFile::ReadOwner | QFile::ExeOwner));
        DdcBrightnessWidget widget(nullptr, {root.filePath("drm"), root.filePath("dev"), root.filePath("ddcutil")});
        const auto snapshot = buildUiMockSnapshot();
        auto external = *snapshot.findOutputByName("HDMI-1");
        external.edid.sha256Hash = QCryptographicHash::hash("test-external-monitor", QCryptographicHash::Sha256).toHex();
        widget.selectOutput(&external, true);
        auto *read = widget.findChild<QPushButton *>("readBrightness");
        auto *write = widget.findChild<QPushButton *>("writeBrightness");
        auto *value = widget.findChild<QSpinBox *>();
        QVERIFY(read && write && value);
        QVERIFY(!write->isEnabled());
        QVERIFY(!root.exists("calls"));
        read->click();
        QTRY_VERIFY(write->isEnabled());
        QCOMPARE(value->value(), 40);
        QCOMPARE(value->maximum(), 200);
        value->setValue(120);
        write->click();
        QTRY_VERIFY(write->isEnabled());
        QCOMPARE(value->value(), 120);
        QFile calls(root.filePath("calls"));
        QVERIFY(calls.open(QIODevice::ReadOnly));
        QCOMPARE(calls.readAll(), QByteArray("--terse --bus 9 getvcp 10\n--terse --bus 9 setvcp 10 120\n--terse --bus 9 getvcp 10\n"));

        // A different physical monitor appeared on the same bus before the next click.
        QVERIFY(put(port + "edid", "replacement"));
        write->click();
        QVERIFY(!write->isEnabled());
        QVERIFY(calls.readAll().isEmpty());
        widget.selectOutput(snapshot.findOutputByName("eDP-1"), true);
        QVERIFY(widget.isHidden());
    }

    void testVideoModePreviewConfirmAndRollback() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        auto snapshot = buildUiMockSnapshot();
        auto &panel = snapshot.outputs.back();
        panel.currentModeId = 101;
        panel.modes = {{101, 1920, 1200, 60, true, true},
                       {102, 1920, 1200, 48}, {103, 1600, 900, 60},
                       {104, 1600, 900, 75, true}, {105, 1920, 1200, 60}};
        const QString state = tmp.filePath("modes.json");
        MockDisplayBackend backend(snapshot, state);
        ConfigManager cfg(tmp.filePath("cfg"), tmp.filePath("autostart"));
        ProfileManager profiles(tmp.filePath("cfg"));
        MainWindow win(&backend, &cfg, &profiles, false);
        auto *rollback = win.rollbackManager();
        rollback->setStateDir(tmp.filePath("state"));
        rollback->setMockStateFileForWatchdog(state);
        win.show();
        auto *resolution = win.findChild<QComboBox *>("resolutionCombo");
        auto *rate = win.findChild<QComboBox *>("refreshRateCombo");
        auto *summary = win.findChild<QLabel *>("pendingDisplaySummary");
        QVERIFY(resolution && resolution->isEnabled());
        QVERIFY(rate && rate->isEnabled());
        QVERIFY(summary && summary->isHidden());
        QCOMPARE(resolution->count(), 2);
        QCOMPARE(rate->count(), 2);
        resolution->setCurrentIndex(resolution->findData(QSize(1600, 900)));
        QVERIFY(resolution->currentText().contains(QStringLiteral("recomendada")));
        QVERIFY(!summary->isHidden());
        QVERIFY(summary->text().contains(panel.name));
        QVERIFY(summary->text().contains(QStringLiteral("1920 × 1200")));
        QVERIFY(summary->text().contains(QStringLiteral("→ 1600 × 900")));
        QCOMPARE(rate->currentData().toULongLong(), 103ULL); // preserve 60 Hz over the preferred 75 Hz
        QVERIFY(rate->findData(QVariant::fromValue<qulonglong>(102)) < 0);
        QCOMPARE(backend.readSnapshot().snapshot.findOutputByName(panel.name)->currentModeId, uint64_t(101));
        resolution->setCurrentIndex(resolution->findData(panel.physicalSize));
        QVERIFY(!win.hasPendingChanges());
        QVERIFY(summary->isHidden());
        rate->setCurrentIndex(rate->findData(QVariant::fromValue<qulonglong>(102)));
        QVERIFY(win.hasPendingChanges());
        QCOMPARE(backend.readSnapshot().snapshot.findOutputByName(panel.name)->refreshHz, 60.);
        QTimer::singleShot(100, &win, [rollback] { QVERIFY(rollback->confirmTransaction().ok()); });
        QVERIFY(QMetaObject::invokeMethod(&win, "onApplyPendingClicked"));
        const auto confirmed = backend.readSnapshot().snapshot;
        QCOMPARE(confirmed.findOutputByName(panel.name)->refreshHz, 48.);
        QCOMPARE(confirmed.findOutputByName(panel.name)->logicalRect, panel.logicalRect);

        resolution->setCurrentIndex(resolution->findData(QSize(1600, 900)));
        QCOMPARE(rate->currentData().toULongLong(), 103ULL); // 60 Hz is closest to 48 Hz
        QTimer::singleShot(100, &win, [&] {
            const auto pending = backend.readSnapshot().snapshot;
            QCOMPARE(pending.findOutputByName(panel.name)->physicalSize, QSize(1600, 900));
            QCOMPARE(pending.findOutputByName(panel.name)->refreshHz, 60.);
            QVERIFY(rollback->revertTransaction().ok());
        });
        QVERIFY(QMetaObject::invokeMethod(&win, "onApplyPendingClicked"));
        const auto reverted = backend.readSnapshot().snapshot;
        const auto *restored = reverted.findOutputByName(panel.name);
        QCOMPARE(restored->currentModeId, uint64_t(102));
        QCOMPARE(restored->refreshHz, 48.);
        QCOMPARE(restored->logicalRect, panel.logicalRect);
        QCOMPARE(restored->physicalSize, panel.physicalSize);
        QCOMPARE(restored->scaleInfo.scalePercent, 115);
        QCOMPARE(rate->currentData().toULongLong(), 102ULL);
        QVERIFY(!win.hasPendingChanges());
        QVERIFY(summary->isHidden());
    }

    void testDragPreviewDiscardAndKeyboardApply() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        ConfigManager cfg(tmp.path() + "/cfg", tmp.path() + "/autostart");
        ProfileManager profiles(tmp.path() + "/cfg");
        const auto initial = buildUiMockSnapshot();
        const QString state = tmp.path() + "/mock.json";
        MockDisplayBackend backend(initial, state);
        MainWindow win(&backend, &cfg, &profiles, false);
        win.rollbackManager()->setStateDir(tmp.path() + "/state");
        win.rollbackManager()->setMockStateFileForWatchdog(state);
        win.show();
        QVERIFY(QTest::qWaitForWindowExposed(&win));
        auto *canvas = win.monitorCanvas();
        const QPoint center = canvas->rect().center();
        // The 90/115 reference is horizontal and centered in the canvas.
        const QPoint source = center - QPoint(45, 0);
        const QPoint drop = center + QPoint(140, 0);
        QTest::mousePress(canvas, Qt::LeftButton, Qt::NoModifier, source);
        QTest::mouseMove(canvas, drop);
        QTest::mouseRelease(canvas, Qt::LeftButton, Qt::NoModifier, drop);
        QVERIFY(win.hasPendingChanges());
        QCOMPARE(backend.readSnapshot().snapshot.findOutputByName("HDMI-1")->logicalRect.x(), 0);
        QVERIFY(QMetaObject::invokeMethod(&win, "onDiscardPendingClicked"));
        QVERIFY(!win.hasPendingChanges());

        QCOMPARE(canvas->selectedOutputName(), QString("HDMI-1"));
        QTest::keyClick(canvas, Qt::Key_Space);
        QTest::keyClick(canvas, Qt::Key_Right);
        QTest::keyClick(canvas, Qt::Key_Right, Qt::ShiftModifier);
        QVERIFY(win.hasPendingChanges());
        QTimer::singleShot(100, &win, [&win] {
            QVERIFY(win.rollbackManager()->confirmTransaction().ok());
        });
        QVERIFY(QMetaObject::invokeMethod(&win, "onApplyPendingClicked"));
        const auto after = backend.readSnapshot().snapshot;
        QCOMPARE(after.findOutputByName("HDMI-1")->logicalRect.topLeft(), QPoint(1670, 6));
        QCOMPARE(after.findOutputByName("eDP-1")->logicalRect.topLeft(), QPoint(0, 0));
        QCOMPARE(after.findOutputByName("HDMI-1")->scaleInfo.scalePercent, 90);
        QCOMPARE(after.findOutputByName("eDP-1")->scaleInfo.scalePercent, 115);
        QVERIFY(!win.hasPendingChanges());
    }

    void testThemesKeyboardNavigationAndExternalEventSync() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());

        ConfigManager cfg(tmp.path() + QStringLiteral("/cfg"),
                          tmp.path() + QStringLiteral("/autostart"));
        cfg.load();
        ProfileManager prof(tmp.path() + QStringLiteral("/cfg"));
        prof.load();

        MockDisplayBackend backend(buildUiMockSnapshot());
        MainWindow win(&backend, &cfg, &prof, false);
        win.eventWatcher()->setDebounceMs(25);
        win.show();
        QVERIFY(QTest::qWaitForWindowExposed(&win));

        // Primary eDP-1 selected initially, no pending edits
        QCOMPARE(win.monitorCanvas()->selectedOutputName(), QStringLiteral("eDP-1"));
        QVERIFY(!win.hasPendingChanges());

        // Switch between Light and Dark DTK palettes and force repaint
        DGuiApplicationHelper::instance()->setPaletteType(DGuiApplicationHelper::LightType);
        win.repaint();
        QImage lightGrab = win.grab().toImage();
        QVERIFY(!lightGrab.isNull());

        DGuiApplicationHelper::instance()->setPaletteType(DGuiApplicationHelper::DarkType);
        win.repaint();
        QImage darkGrab = win.grab().toImage();
        QVERIFY(!darkGrab.isNull());

        // Keyboard navigation on MonitorCanvasWidget (Left arrow selects HDMI-1)
        win.monitorCanvas()->setFocus();
        QTest::keyClick(win.monitorCanvas(), Qt::Key_Left);
        QCOMPARE(win.monitorCanvas()->selectedOutputName(), QStringLiteral("HDMI-1"));

        QTest::keyClick(win.monitorCanvas(), Qt::Key_Right);
        QCOMPARE(win.monitorCanvas()->selectedOutputName(), QStringLiteral("eDP-1"));

        // Simulate external XRandR scale change (e.g. user ran xrandr externally changing HDMI-1 to 100%)
        DisplaySnapshot externalSnap = buildUiMockSnapshot();
        externalSnap.outputs[0].currentTransform = Matrix3x3::identity();
        externalSnap.outputs[0].scaleInfo =
            ScaleMath::classifyMatrix(externalSnap.outputs[0].currentTransform);
        externalSnap.outputs[0].logicalRect = QRect(0, 6, 1600, 900);
        externalSnap.outputs[1].logicalRect = QRect(1600, 0, 1670, 1044);
        externalSnap.screenSize = {3270, 1044};
        backend.setSnapshot(externalSnap, true);

        QTRY_COMPARE_WITH_TIMEOUT(
            win.observedSnapshot().findOutputByName(QStringLiteral("HDMI-1"))->scaleInfo.scalePercent,
            100,
            1500);
        QCOMPARE(backend.applyCallCount(), 0);

        // Embedded QRC icons must be initialized and non-null even via static dscale_ui linkage
        QVERIFY(QFile::exists(QStringLiteral(":/icons/app.svg")));
        QVERIFY(QFile::exists(QStringLiteral(":/icons/tray-dark.svg")));
        QVERIFY(QFile::exists(QStringLiteral(":/icons/tray-light.svg")));
        QVERIFY(!QIcon(QStringLiteral(":/icons/app.svg")).isNull());

        // Initial window geometry must expand to >= 915x910 when screen space allows,
        // and clamp cleanly to availableGeometry() on smaller virtual screens.
        const QRect avail = QGuiApplication::primaryScreen()->availableGeometry();
        const int expectedMinW = std::min(915, avail.width() - 32);
        const int expectedMinH = std::min(910, avail.height() - 36);
        QVERIFY2(win.width() >= expectedMinW, qPrintable(QString::number(win.width())));
        QVERIFY2(win.height() >= expectedMinH, qPrintable(QString::number(win.height())));
    }

    void testConfirmScaleDialogModalCountdownAndRevert() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString mockStateFile = tmp.path() + QStringLiteral("/ui_modal.json");

        ConfigManager cfg(tmp.path() + QStringLiteral("/cfg"),
                          tmp.path() + QStringLiteral("/autostart"));
        cfg.load();
        ProfileManager prof(tmp.path() + QStringLiteral("/cfg"));
        prof.load();

        MockDisplayBackend backend(buildUiMockSnapshot(), mockStateFile);
        MainWindow win(&backend, &cfg, &prof, false);
        win.rollbackManager()->setStateDir(tmp.path() + QStringLiteral("/state"));
        win.rollbackManager()->setMockStateFileForWatchdog(mockStateFile);

        QMap<QString, int> req;
        req[QStringLiteral("eDP-1")] = 105;

        QVERIFY(win.rollbackManager()->beginScaleTransaction(req, 10).ok());
        QVERIFY(win.rollbackManager()->isTransactionActive());

        ConfirmScaleDialog dlg(win.rollbackManager(), {}, &win);
        // Schedule automatic reject (revert) once modal loop starts spinning
        QTimer::singleShot(150, &dlg, [&dlg]() {
            QVERIFY(dlg.isVisible());
            dlg.reject();
        });
        dlg.exec();

        QVERIFY(!win.rollbackManager()->isTransactionActive());
        QCOMPARE(backend.readSnapshot().snapshot.findOutputByName(QStringLiteral("eDP-1"))
                     ->scaleInfo.scalePercent,
                 115);
    }
};

int main(int argc, char *argv[]) {
    if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    DApplication app(argc, argv);
    TestUiDesktop tc;
    return QTest::qExec(&tc, argc, argv);
}

#include "test_ui_desktop.moc"
