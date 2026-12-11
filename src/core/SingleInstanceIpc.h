#pragma once

#include "core/Types.h"
#include <QJsonObject>
#include <QLocalServer>
#include <QObject>
#include <functional>

namespace dscale {

class SingleInstanceIpc : public QObject {
    Q_OBJECT

public:
    using CommandHandler = std::function<QJsonObject(const QJsonObject &request)>;

    explicit SingleInstanceIpc(const QString &socketNameOverride = QString(),
                               QObject *parent = nullptr);
    ~SingleInstanceIpc() override;

    QString socketName() const { return socketName_; }

    // Attempts to become the primary instance for this graphical session.
    // Returns false if another primary instance is already listening and responsive.
    bool startPrimaryServer(CommandHandler handler);
    void stopServer();

    static bool isPrimaryInstanceRunning(const QString &socketName = QString());
    static QJsonObject sendRequest(const QJsonObject &request,
                                   int timeoutMs = 5000,
                                   bool *deliveredOut = nullptr,
                                   const QString &socketName = QString());

    static QString defaultSessionSocketName();

Q_SIGNALS:
    void activateRequested();

private Q_SLOTS:
    void onNewConnection();

private:
    QString socketName_;
    QLocalServer server_;
    CommandHandler handler_;
};

} // namespace dscale
