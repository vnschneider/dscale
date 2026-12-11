#include "backend/MockDisplayBackend.h"
#include "backend/XRandRBackend.h"
#include "core/Types.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QLocalSocket>
#include <QTimer>
#include <memory>

// Exit codes:
//   0 = Confirmed cleanly (no rollback needed)
//   2 = Reverted safely (timeout, REVERT command, or parent crash/EOF)
//   3 = Error reading snapshot or connecting IPC

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("dscale-watchdog"));
    app.setApplicationVersion(QStringLiteral("0.1.0"));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("DScale transactional display rollback watchdog (user-space, no GUI)"));
    parser.addHelpOption();

    QCommandLineOption optSnapshot(QStringLiteral("snapshot"),
                                   QStringLiteral("Path to snapshot JSON file."),
                                   QStringLiteral("path"));
    QCommandLineOption optSocket(QStringLiteral("socket"),
                                 QStringLiteral("Parent QLocalServer socket path."),
                                 QStringLiteral("socket"));
    QCommandLineOption optToken(QStringLiteral("token"),
                                QStringLiteral("Expected transaction token."),
                                QStringLiteral("token"));
    QCommandLineOption optTimeoutMs(QStringLiteral("timeout-ms"),
                                    QStringLiteral("Monotonic timeout in milliseconds."),
                                    QStringLiteral("ms"),
                                    QStringLiteral("15000"));
    QCommandLineOption optMockState(QStringLiteral("mock-state"),
                                    QStringLiteral("Optional mock backend state file for tests."),
                                    QStringLiteral("path"));

    parser.addOption(optSnapshot);
    parser.addOption(optSocket);
    parser.addOption(optToken);
    parser.addOption(optTimeoutMs);
    parser.addOption(optMockState);
    parser.process(app);

    const QString snapshotPath = parser.value(optSnapshot);
    const QString socketPath = parser.value(optSocket);
    const QString expectedToken = parser.value(optToken);
    const int timeoutMs = std::clamp(parser.value(optTimeoutMs).toInt(), 200, 120000);
    const QString mockStatePath = parser.value(optMockState);

    if (snapshotPath.isEmpty() || socketPath.isEmpty() || expectedToken.isEmpty()) {
        return 3;
    }

    QFile sf(snapshotPath);
    if (!sf.open(QIODevice::ReadOnly)) {
        return 3;
    }
    QJsonParseError parseErr{};
    const QJsonDocument doc = QJsonDocument::fromJson(sf.readAll(), &parseErr);
    sf.close();
    if (parseErr.error != QJsonParseError::NoError || !doc.isObject()) {
        return 3;
    }

    const QJsonObject rootObj = doc.object();
    if (rootObj[QStringLiteral("token")].toString() != expectedToken) {
        return 3;
    }
    const dscale::DisplaySnapshot savedSnapshot =
        dscale::DisplaySnapshot::fromJson(rootObj[QStringLiteral("snapshot")].toObject());

    std::unique_ptr<dscale::DisplayBackend> backend;
    if (!mockStatePath.isEmpty()) {
        backend = std::make_unique<dscale::MockDisplayBackend>(savedSnapshot, mockStatePath);
    } else {
        backend = std::make_unique<dscale::XRandRBackend>();
    }

    QLocalSocket sock;
    sock.connectToServer(socketPath);
    if (!sock.waitForConnected(2000)) {
        return 3;
    }

    bool settled = false;
    auto executeRollbackAndQuit = [&](int code) {
        if (settled) {
            return;
        }
        settled = true;
        backend->restoreSnapshot(savedSnapshot);
        QFile::remove(snapshotPath);
        app.exit(code);
    };

    auto confirmAndQuit = [&]() {
        if (settled) {
            return;
        }
        settled = true;
        QFile::remove(snapshotPath);
        app.exit(0);
    };

    QObject::connect(&sock, &QLocalSocket::readyRead, &app, [&]() {
        while (sock.canReadLine()) {
            const QString line = QString::fromUtf8(sock.readLine()).trimmed();
            if (line == QStringLiteral("CONFIRM ") + expectedToken) {
                confirmAndQuit();
                return;
            }
            if (line.startsWith(QStringLiteral("REVERT"))) {
                executeRollbackAndQuit(2);
                return;
            }
        }
    });

    // If parent process crashes (SIGKILL / SIGSEGV) or closes window abruptly without CONFIRM:
    QObject::connect(&sock, &QLocalSocket::disconnected, &app, [&]() {
        if (!settled) {
            executeRollbackAndQuit(2);
        }
    });

    // Monotonic timer check independent of wall-clock jumps
    QElapsedTimer monotonic;
    monotonic.start();
    QTimer checkTimer;
    checkTimer.setInterval(50);
    QObject::connect(&checkTimer, &QTimer::timeout, &app, [&]() {
        if (!settled && monotonic.elapsed() >= timeoutMs) {
            executeRollbackAndQuit(2);
        }
    });
    checkTimer.start();

    // Signal parent that watchdog has loaded snapshot and armed monotonic timer!
    sock.write("READY\n");
    sock.flush();

    return app.exec();
}
