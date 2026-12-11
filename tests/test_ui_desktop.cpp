#include "backend/MockDisplayBackend.h"
#include "core/ConfigManager.h"
#include "core/MonitorManager.h"
#include "core/ProfileManager.h"
#include "ui/ConfirmScaleDialog.h"
#include "ui/MainWindow.h"

#include <DApplication>
#include <DGuiApplicationHelper>
#include <QFile>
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
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    DApplication app(argc, argv);
    TestUiDesktop tc;
    return QTest::qExec(&tc, argc, argv);
}

#include "test_ui_desktop.moc"
