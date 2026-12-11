#include "core/SingleInstanceIpc.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QElapsedTimer>
#include <QJsonDocument>
#include <QLocalSocket>
#include <unistd.h>

namespace dscale {

QString SingleInstanceIpc::defaultSessionSocketName() {
    QString disp = qEnvironmentVariable("DISPLAY", QStringLiteral(":0"));
    disp.replace(QLatin1Char('/'), QLatin1Char('_'));
    disp.replace(QLatin1Char(':'), QLatin1Char('_'));
    return QStringLiteral("dscale-ipc-u%1%2").arg(static_cast<uint>(::getuid())).arg(disp);
}

SingleInstanceIpc::SingleInstanceIpc(const QString &socketNameOverride, QObject *parent)
    : QObject(parent),
      socketName_(socketNameOverride.isEmpty() ? defaultSessionSocketName() : socketNameOverride) {
    connect(&server_, &QLocalServer::newConnection, this, &SingleInstanceIpc::onNewConnection);
}

SingleInstanceIpc::~SingleInstanceIpc() {
    stopServer();
}

bool SingleInstanceIpc::isPrimaryInstanceRunning(const QString &socketName) {
    const QString target = socketName.isEmpty() ? defaultSessionSocketName() : socketName;
    bool delivered = false;
    QJsonObject ping;
    ping[QStringLiteral("cmd")] = QStringLiteral("ping");
    const QJsonObject resp = sendRequest(ping, 800, &delivered, target);
    return delivered && resp[QStringLiteral("ok")].toBool();
}

bool SingleInstanceIpc::startPrimaryServer(CommandHandler handler) {
    if (isPrimaryInstanceRunning(socketName_)) {
        return false;
    }

    // Stale socket cleanup
    QLocalServer::removeServer(socketName_);
    server_.setSocketOptions(QLocalServer::UserAccessOption);
    if (!server_.listen(socketName_)) {
        return false;
    }
    handler_ = std::move(handler);
    return true;
}

void SingleInstanceIpc::stopServer() {
    if (server_.isListening()) {
        server_.close();
        QLocalServer::removeServer(socketName_);
    }
}

void SingleInstanceIpc::onNewConnection() {
    while (QLocalSocket *client = server_.nextPendingConnection()) {
        connect(client, &QLocalSocket::readyRead, this, [this, client]() {
            if (!client->canReadLine()) {
                return;
            }
            const QByteArray raw = client->readLine().trimmed();
            QJsonParseError err{};
            const QJsonDocument doc = QJsonDocument::fromJson(raw, &err);
            QJsonObject resp;
            if (err.error != QJsonParseError::NoError || !doc.isObject()) {
                resp[QStringLiteral("ok")] = false;
                resp[QStringLiteral("error")] = QStringLiteral("Malformed IPC JSON request.");
            } else {
                const QJsonObject req = doc.object();
                const QString cmd = req[QStringLiteral("cmd")].toString();
                if (cmd == QStringLiteral("ping")) {
                    resp[QStringLiteral("ok")] = true;
                } else if (cmd == QStringLiteral("activate")) {
                    Q_EMIT activateRequested();
                    resp[QStringLiteral("ok")] = true;
                } else if (handler_) {
                    resp = handler_(req);
                } else {
                    resp[QStringLiteral("ok")] = false;
                    resp[QStringLiteral("error")] = QStringLiteral("No IPC command handler.");
                }
            }
            client->write(QJsonDocument(resp).toJson(QJsonDocument::Compact) + "\n");
            client->flush();
            client->disconnectFromServer();
        });
        connect(client, &QLocalSocket::disconnected, client, &QObject::deleteLater);
    }
}

QJsonObject SingleInstanceIpc::sendRequest(const QJsonObject &request,
                                           int timeoutMs,
                                           bool *deliveredOut,
                                           const QString &socketName) {
    if (deliveredOut) *deliveredOut = false;
    const QString target = socketName.isEmpty() ? defaultSessionSocketName() : socketName;

    QLocalSocket sock;
    sock.connectToServer(target);

    QElapsedTimer timer;
    timer.start();
    const int connectBudget = std::min(timeoutMs, 1000);
    while (sock.state() != QLocalSocket::ConnectedState && timer.elapsed() < connectBudget) {
        if (QCoreApplication::instance()) {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        }
        if (sock.state() == QLocalSocket::UnconnectedState) {
            return {};
        }
        if (sock.state() != QLocalSocket::ConnectedState) {
            sock.waitForConnected(10);
        }
    }
    if (sock.state() != QLocalSocket::ConnectedState) {
        return {};
    }

    sock.write(QJsonDocument(request).toJson(QJsonDocument::Compact) + "\n");
    sock.flush();

    while (!sock.canReadLine() && timer.elapsed() < timeoutMs) {
        if (QCoreApplication::instance()) {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        }
        if (!sock.canReadLine()) {
            sock.waitForReadyRead(10);
        }
        if (sock.state() == QLocalSocket::UnconnectedState && !sock.canReadLine()) {
            break;
        }
    }

    if (!sock.canReadLine()) {
        return {};
    }

    const QByteArray line = sock.readLine().trimmed();
    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(line, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return {};
    }

    if (deliveredOut) *deliveredOut = true;
    return doc.object();
}

} // namespace dscale
