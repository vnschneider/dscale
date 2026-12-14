#include <applet.h>
#include <pluginfactory.h>
#include <QProcess>

class DockApplet final : public ds::DApplet {
    Q_OBJECT
public:
    using DApplet::DApplet;

    // The regular GUI entry point handles both cold start and IPC activation.
    Q_INVOKABLE bool openDScale() {
        return QProcess::startDetached(QStringLiteral("dscale"), QStringList{});
    }
};

D_APPLET_CLASS(DockApplet)
#include "DockApplet.moc"
