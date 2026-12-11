#pragma once

#include "core/Types.h"
#include <QObject>

namespace dscale {

struct SnapshotReadResult {
    ResultStatus status;
    DisplaySnapshot snapshot;
};

class DisplayBackend : public QObject {
    Q_OBJECT

public:
    explicit DisplayBackend(QObject *parent = nullptr) : QObject(parent) {}
    ~DisplayBackend() override = default;

    virtual QString backendName() const = 0;
    virtual SessionKind detectSessionKind() const = 0;
    virtual bool canModifyDisplay(QString *reasonOut = nullptr) const = 0;

    virtual SnapshotReadResult readSnapshot(bool forceHardwareProbe = false) = 0;
    virtual ResultStatus startEventMonitoring() = 0;
    virtual void stopEventMonitoring() = 0;

    virtual ResultStatus applyPlan(const ApplyPlan &plan) = 0;
    virtual ResultStatus restoreSnapshot(const DisplaySnapshot &savedSnapshot) = 0;

Q_SIGNALS:
    void rawDisplayEvent();
};

} // namespace dscale
