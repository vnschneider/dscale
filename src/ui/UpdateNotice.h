#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QTimer>

class QMainWindow;
class QLabel;
class QPushButton;
class QWidget;

namespace dscale {

class UpdateNotice final : public QObject {
    Q_OBJECT
public:
    explicit UpdateNotice(QMainWindow *window, QUrl releaseEndpoint = {});
    void setAutomaticChecks(bool enabled);
    void checkNow();
    bool isChecking() const { return checking_; }
    QString checkStatus() const { return checkStatus_; }

Q_SIGNALS:
    void checkStatusChanged();

private:
    void check(bool manual);
    void finishCheck(const QString &status);
    void notify(const QString &version);
    void update();

    QNetworkAccessManager network_;
    QTimer automaticTimer_;
    bool checking_{false};
    QString checkStatus_;
    QUrl releaseEndpoint_;
    QWidget *banner_;
    QLabel *message_;
    QPushButton *updateButton_;
    QPushButton *notesButton_;
    QUrl notes_;
    QUrl package_;
    QByteArray digest_;
    QString packageName_;
};

} // namespace dscale
