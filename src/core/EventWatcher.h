#pragma once

#include "backend/DisplayBackend.h"
#include <QFlags>
#include <QObject>
#include <QTimer>

namespace dscale {

enum class DisplayChangeFlag {
    None = 0,
    TopologyChanged = 1 << 0,
    ScaleChanged = 1 << 1,
    ModeOrGeometryChanged = 1 << 2,
    PrimaryChanged = 1 << 3
};
Q_DECLARE_FLAGS(DisplayChangeFlags, DisplayChangeFlag)
Q_DECLARE_OPERATORS_FOR_FLAGS(DisplayChangeFlags)

class EventWatcher : public QObject {
    Q_OBJECT

public:
    explicit EventWatcher(DisplayBackend *backend,
                          int debounceMs = 400,
                          QObject *parent = nullptr);

    ResultStatus start();
    void stop();

    void setDebounceMs(int ms);
    int debounceMs() const { return debounceMs_; }

    // Suppress intermediate self-generated XRandR event storms while writing a plan,
    // then reconcile once when endOwnTransaction() is called.
    void beginOwnTransaction();
    void endOwnTransaction();

    const DisplaySnapshot &lastSnapshot() const { return lastSnapshot_; }
    SnapshotReadResult forceRefresh(bool hardwareProbe = false);

    static DisplayChangeFlags diffSnapshots(const DisplaySnapshot &before,
                                            const DisplaySnapshot &after);

Q_SIGNALS:
    void snapshotChanged(const dscale::DisplaySnapshot &snapshot,
                         dscale::DisplayChangeFlags changes,
                         bool externalChange);
    void resumedFromSuspend();

private Q_SLOTS:
    void onRawBackendEvent();
    void onDebounceTimeout();
    void onPrepareForSleep(bool goingToSleep);

private:
    DisplayBackend *backend_{nullptr};
    QTimer debounceTimer_;
    int debounceMs_{400};
    bool suppressOwnEvents_{false};
    bool hasBaseline_{false};
    DisplaySnapshot lastSnapshot_;
};

} // namespace dscale
