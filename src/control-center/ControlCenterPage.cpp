#include <dccfactory.h>
#include <QProcess>
#include <QTimer>

class ControlCenterPage final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString report READ report NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
public:
    explicit ControlCenterPage(QObject *parent = nullptr) : QObject(parent) {
        deadline_.setSingleShot(true);
        connect(&deadline_, &QTimer::timeout, &reader_, &QProcess::kill);
        connect(&reader_, &QProcess::finished, this, [this](int code, QProcess::ExitStatus exit) {
            deadline_.stop();
            report_ = (code == 0 && exit == QProcess::NormalExit)
                ? QString::fromUtf8(reader_.readAllStandardOutput()).trimmed()
                : tr("Não foi possível consultar o DScale nesta sessão.");
            emit changed();
        });
        connect(&reader_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart) {
                deadline_.stop();
                report_ = tr("Executável dscale indisponível.");
                emit changed();
            }
        });
    }

    QString report() const { return report_; }
    bool busy() const { return reader_.state() != QProcess::NotRunning; }

    Q_INVOKABLE void refresh() {
        if (busy()) return;
        reader_.start(QStringLiteral("dscale"), {QStringLiteral("--status")});
        deadline_.start(8000);
        emit changed();
    }
    Q_INVOKABLE bool openDScale() {
        return QProcess::startDetached(QStringLiteral("dscale"), QStringList{});
    }

signals:
    void changed();

private:
    QString report_;
    QProcess reader_;
    QTimer deadline_;
};

DCC_FACTORY_CLASS(ControlCenterPage)
#include "ControlCenterPage.moc"
