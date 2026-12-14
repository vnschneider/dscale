#pragma once

#include "core/Types.h"
#include <QWidget>

class QLabel;
class QPushButton;
class QSpinBox;
class QProcess;

namespace dscale {

// Paths are injectable so tests never probe or write real monitor hardware.
struct DdcPaths {
    QString drm = QStringLiteral("/sys/class/drm");
    QString devices = QStringLiteral("/dev");
    QString executable = QStringLiteral("ddcutil");
};

class DdcBrightnessWidget : public QWidget {
    Q_OBJECT
public:
    explicit DdcBrightnessWidget(QWidget *parent = nullptr, DdcPaths paths = {});
    void selectOutput(const OutputState *output, bool enabled);

private:
    enum class Action { Read, Write, Verify };
    void run(Action action);
    void resetControls(const QString &message);
    void finish(Action action, const QByteArray &output, bool success);

    DdcPaths paths_;
    QString connector_;
    QString edidHash_;
    bool available_{false};
    int requested_{0};
    QProcess *process_{nullptr};
    QLabel *status_;
    QPushButton *read_;
    QSpinBox *value_;
    QPushButton *write_;
};

} // namespace dscale
