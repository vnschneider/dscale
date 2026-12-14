#pragma once

#include <QObject>

struct xcb_connection_t;
class QSocketNotifier;

namespace dscale {

class GlobalShortcut : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    ~GlobalShortcut() override;
    QString setEnabled(bool enabled);

Q_SIGNALS:
    void activated();
    void registrationFailed(const QString &message);

private:
    void release();
    xcb_connection_t *connection_{nullptr};
    QSocketNotifier *notifier_{nullptr};
};

} // namespace dscale
