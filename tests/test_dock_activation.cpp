#include "core/SingleInstanceIpc.h"
#include <applet.h>
#include <pluginfactory.h>
#include <QPluginLoader>
#include <QSignalSpy>
#include <QTest>
#include <memory>

class DockActivationTest : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void activatesExistingInstance() {
        dscale::SingleInstanceIpc primary;
        QVERIFY(primary.startPrimaryServer({}));
        QSignalSpy activation(&primary, &dscale::SingleInstanceIpc::activateRequested);

        QPluginLoader loader(qEnvironmentVariable("DSCALE_TEST_DOCK"));
        auto *factory = qobject_cast<ds::DAppletFactory *>(loader.instance());
        QVERIFY2(factory, qPrintable(loader.errorString()));
        std::unique_ptr<ds::DApplet> applet(factory->create());
        QVERIFY(applet);
        bool launched = false;
        QVERIFY(QMetaObject::invokeMethod(applet.get(), "openDScale", Q_RETURN_ARG(bool, launched)));
        QVERIFY(launched);
        QTRY_COMPARE_WITH_TIMEOUT(activation.count(), 1, 5000);
    }
};

QTEST_GUILESS_MAIN(DockActivationTest)
#include "test_dock_activation.moc"
