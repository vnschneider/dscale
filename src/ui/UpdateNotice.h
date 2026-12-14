#pragma once

#include <QObject>
#include <QNetworkAccessManager>

class QMainWindow;
class QLabel;
class QPushButton;
class QWidget;

namespace dscale {

class UpdateNotice final : public QObject {
    Q_OBJECT
public:
    explicit UpdateNotice(QMainWindow *window, QUrl releaseEndpoint = {});

private:
    void check();
    void notify(const QString &version);
    void update();

    QNetworkAccessManager network_;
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
