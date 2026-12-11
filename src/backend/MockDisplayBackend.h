#pragma once

#include "backend/DisplayBackend.h"

namespace dscale {

class MockDisplayBackend : public DisplayBackend {
    Q_OBJECT

public:
    explicit MockDisplayBackend(const DisplaySnapshot &initialSnapshot,
                                const QString &sharedStateFilePath = QString(),
                                QObject *parent = nullptr);

    QString backendName() const override { return QStringLiteral("Mock"); }
    SessionKind detectSessionKind() const override;
    bool canModifyDisplay(QString *reasonOut = nullptr) const override;

    SnapshotReadResult readSnapshot(bool forceHardwareProbe = false) override;
    ResultStatus startEventMonitoring() override;
    void stopEventMonitoring() override;

    ResultStatus applyPlan(const ApplyPlan &plan) override;
    ResultStatus restoreSnapshot(const DisplaySnapshot &savedSnapshot) override;

    // Test hooks
    void setSnapshot(const DisplaySnapshot &snapshot, bool emitEvent = true);
    void setFailOnCrtcIndex(int failIndex); // -1 disables failure injection
    int applyCallCount() const { return applyCallCount_; }
    int restoreCallCount() const { return restoreCallCount_; }
    void triggerSimulatedEvent() { Q_EMIT rawDisplayEvent(); }

    static DisplaySnapshot loadStateFile(const QString &path, bool *ok = nullptr);
    static bool saveStateFile(const QString &path, const DisplaySnapshot &snapshot);

private:
    DisplaySnapshot snapshot_;
    QString sharedStateFilePath_;
    bool monitoring_{false};
    int failOnCrtcIndex_{-1};
    int applyCallCount_{0};
    int restoreCallCount_{0};
};

} // namespace dscale
