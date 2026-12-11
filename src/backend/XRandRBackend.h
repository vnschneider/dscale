#pragma once

#include "backend/DisplayBackend.h"
#include <QSocketNotifier>

struct _XDisplay;

namespace dscale {

class XRandRBackend : public DisplayBackend {
    Q_OBJECT

public:
    explicit XRandRBackend(QObject *parent = nullptr);
    ~XRandRBackend() override;

    QString backendName() const override { return QStringLiteral("XRandR"); }
    SessionKind detectSessionKind() const override;
    bool canModifyDisplay(QString *reasonOut = nullptr) const override;

    SnapshotReadResult readSnapshot(bool forceHardwareProbe = false) override;
    ResultStatus startEventMonitoring() override;
    void stopEventMonitoring() override;

    ResultStatus applyPlan(const ApplyPlan &plan) override;
    ResultStatus restoreSnapshot(const DisplaySnapshot &savedSnapshot) override;

    static double queryDeepinGlobalScale();

private Q_SLOTS:
    void onXSocketActivated();

private:
    _XDisplay *eventDisplay_{nullptr};
    QSocketNotifier *socketNotifier_{nullptr};
    int rrEventBase_{0};
    int rrErrorBase_{0};
};

} // namespace dscale
