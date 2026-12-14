#include "backend/XRandRBackend.h"
#include "cli/CliRunner.h"
#include "core/ConfigManager.h"
#include "core/ProfileManager.h"
#include "core/SingleInstanceIpc.h"
#include "ui/MainWindow.h"

#include <DAboutDialog>
#include <DApplication>
#include <QIcon>
#include <QLibraryInfo>
#include <QLocale>
#include <QProcess>
#include <QSystemTrayIcon>
#include <QTranslator>
#include <memory>

DWIDGET_USE_NAMESPACE

namespace {

QStringList collectRawArgs(int argc, char *argv[]) {
    QStringList list;
    list.reserve(argc);
    for (int i = 0; i < argc; ++i) {
        list.append(QString::fromLocal8Bit(argv[i]));
    }
    return list;
}

void installTranslations(QCoreApplication &app) {
    auto *qtTr = new QTranslator(&app);
    if (qtTr->load(QLocale::system(),
                   QStringLiteral("qtbase"),
                   QStringLiteral("_"),
                   QLibraryInfo::path(QLibraryInfo::TranslationsPath))) {
        app.installTranslator(qtTr);
    }

    auto *appTr = new QTranslator(&app);
    const QStringList searchDirs = {
        app.applicationDirPath() + QStringLiteral("/translations"),
        QStringLiteral("/usr/share/dscale/translations"),
    };
    for (const QString &dir : searchDirs) {
        if (appTr->load(QLocale::system(), QStringLiteral("dscale"), QStringLiteral("_"), dir)) {
            app.installTranslator(appTr);
            break;
        }
    }
}

} // namespace

int main(int argc, char *argv[]) {
    Q_INIT_RESOURCE(dscale);
    const QStringList rawArgs = collectRawArgs(argc, argv);

    // Fast path for headless / terminal CLI flags (--help, --version, --list, --status, --diagnose,
    // --set, --profile, --reset) without spinning up a DTK GUI window!
    if (dscale::CliRunner::isHeadlessCliInvocation(rawArgs)) {
        QCoreApplication cliApp(argc, argv);
        cliApp.setOrganizationName(QStringLiteral("dscale"));
        cliApp.setApplicationName(QStringLiteral("dscale"));
        cliApp.setApplicationVersion(QStringLiteral(DSCALE_VERSION));
        installTranslations(cliApp);

        const dscale::CliOutcome res = dscale::CliRunner::execute(cliApp.arguments());
        return res.exitCode;
    }

    DApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("dscale"));
    app.setApplicationName(QStringLiteral("dscale"));
    app.setApplicationDisplayName(QStringLiteral("DScale"));
    app.setProductName(QStringLiteral("DScale"));
    app.setApplicationHomePage(QStringLiteral("https://dscale.fabitz.com.br/"));
    app.setApplicationVersion(QStringLiteral(DSCALE_VERSION));
    app.setProductIcon(QIcon(QStringLiteral(":/icons/app.svg")));
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/app.svg")));
    app.setApplicationLicense(QStringLiteral("GPL-3.0-or-later"));
    app.setApplicationDescription(QObject::tr(
        "Suas telas. Sua escala.\n\n"
        "Gerenciador nativo de escalas por monitor via XRandR para sessões X11 no Deepin.\n"
        "Projeto independente, sem endosso oficial do projeto Deepin."));
    app.loadTranslator();
    installTranslations(app);

    const dscale::CliOutcome outcome = dscale::CliRunner::execute(app.arguments());
    if (outcome.mode == dscale::CliDispatchMode::HandledExit) {
        return outcome.exitCode;
    }

    // Single-instance check per X11 display session
    dscale::SingleInstanceIpc ipc;
    if (dscale::SingleInstanceIpc::isPrimaryInstanceRunning(ipc.socketName())) {
        if (!outcome.startMinimizedInTray && !outcome.isAutostartLaunch) {
            QJsonObject req;
            req[QStringLiteral("cmd")] = QStringLiteral("activate");
            dscale::SingleInstanceIpc::sendRequest(req, 1500);
        }
        return 0;
    }

    dscale::ConfigManager configManager;
    configManager.load();

    dscale::ProfileManager profileManager;
    profileManager.load();

    dscale::XRandRBackend backend;
    auto window = std::make_unique<dscale::MainWindow>(
        &backend, &configManager, &profileManager, outcome.isAutostartLaunch);
    const QString executable = app.applicationFilePath();
    bool restart = false;
    QStringList restartArgs;
    QObject::connect(window.get(), &dscale::MainWindow::restartAfterUpdate, &app, [&](bool startInTray) {
        restart = true;
        if (startInTray) restartArgs << QStringLiteral("--tray");
        QCoreApplication::exit(0);
    });
    window->enableUpdateChecks();

    ipc.startPrimaryServer([&window](const QJsonObject &req) {
        return window->handleIpcCommand(req);
    });
    QObject::connect(&ipc,
                     &dscale::SingleInstanceIpc::activateRequested,
                     window.get(),
                     &dscale::MainWindow::activateAndRaise);

    // Do not quit event loop when closing window to tray; quit explicitly via Tray/Menu!
    const bool trayOk = QSystemTrayIcon::isSystemTrayAvailable();
    app.setQuitOnLastWindowClosed(!trayOk);

    const bool startHidden =
        trayOk && (outcome.startMinimizedInTray ||
                   (outcome.isAutostartLaunch && configManager.settings().startMinimized));

    if (!startHidden) {
        window->show();
    }

    DApplication::registerDDESession();
    const int result = app.exec();
    ipc.stopServer();
    window.reset();
    if (restart && !QProcess::startDetached(executable, restartArgs)) {
        qWarning("Could not restart DScale after the update");
        return 1;
    }
    return result;
}
