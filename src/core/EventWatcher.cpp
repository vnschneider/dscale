#include "core/EventWatcher.h"

#include <QDBusConnection>

namespace dscale {

EventWatcher::EventWatcher(DisplayBackend *backend, int debounceMs, QObject *parent)
    : QObject(parent), backend_(backend), debounceMs_(debounceMs) {
    debounceTimer_.setSingleShot(true);
    debounceTimer_.setInterval(debounceMs_);

    connect(backend_, &DisplayBackend::rawDisplayEvent, this, &EventWatcher::onRawBackendEvent);
    connect(&debounceTimer_, &QTimer::timeout, this, &EventWatcher::onDebounceTimeout);
}

ResultStatus EventWatcher::start() {
    const SnapshotReadResult initial = backend_->readSnapshot(false);
    if (initial.status.ok()) {
        lastSnapshot_ = initial.snapshot;
        hasBaseline_ = true;
    }

    // Subscribe to systemd-logind PrepareForSleep(bool) via System D-Bus (event-driven suspend/resume)
    if (QDBusConnection::systemBus().isConnected()) {
        QDBusConnection::systemBus().connect(
            QStringLiteral("org.freedesktop.login1"),
            QStringLiteral("/org/freedesktop/login1"),
            QStringLiteral("org.freedesktop.login1.Manager"),
            QStringLiteral("PrepareForSleep"),
            this,
            SLOT(onPrepareForSleep(bool)));
    }

    return backend_->startEventMonitoring();
}

void EventWatcher::stop() {
    debounceTimer_.stop();
    backend_->stopEventMonitoring();
}

void EventWatcher::setDebounceMs(int ms) {
    debounceMs_ = std::max(10, ms);
    debounceTimer_.setInterval(debounceMs_);
}

void EventWatcher::beginOwnTransaction() {
    suppressOwnEvents_ = true;
    debounceTimer_.stop();
}

void EventWatcher::endOwnTransaction() {
    suppressOwnEvents_ = false;
    const SnapshotReadResult cur = backend_->readSnapshot(false);
    if (cur.status.ok()) {
        const DisplayChangeFlags changes =
            hasBaseline_ ? diffSnapshots(lastSnapshot_, cur.snapshot) : DisplayChangeFlag::TopologyChanged;
        lastSnapshot_ = cur.snapshot;
        hasBaseline_ = true;
        if (changes != DisplayChangeFlag::None) {
            Q_EMIT snapshotChanged(lastSnapshot_, changes, false);
        }
    }
}

SnapshotReadResult EventWatcher::forceRefresh(bool hardwareProbe) {
    const SnapshotReadResult cur = backend_->readSnapshot(hardwareProbe);
    if (cur.status.ok()) {
        const DisplayChangeFlags changes =
            hasBaseline_ ? diffSnapshots(lastSnapshot_, cur.snapshot) : DisplayChangeFlag::TopologyChanged;
        lastSnapshot_ = cur.snapshot;
        hasBaseline_ = true;
        if (changes != DisplayChangeFlag::None) {
            Q_EMIT snapshotChanged(lastSnapshot_, changes, true);
        }
    }
    return cur;
}

void EventWatcher::onRawBackendEvent() {
    if (suppressOwnEvents_) {
        return;
    }
    debounceTimer_.start(debounceMs_);
}

void EventWatcher::onPrepareForSleep(bool goingToSleep) {
    if (!goingToSleep) {
        Q_EMIT resumedFromSuspend();
        // Give kernel DRM/i915 a short settle window upon wake before reconciling once
        debounceTimer_.start(std::max(debounceMs_, 700));
    }
}

void EventWatcher::onDebounceTimeout() {
    if (suppressOwnEvents_) {
        return;
    }
    const SnapshotReadResult cur = backend_->readSnapshot(false);
    if (!cur.status.ok()) {
        return;
    }

    if (!hasBaseline_) {
        lastSnapshot_ = cur.snapshot;
        hasBaseline_ = true;
        Q_EMIT snapshotChanged(lastSnapshot_, DisplayChangeFlag::TopologyChanged, true);
        return;
    }

    const DisplayChangeFlags changes = diffSnapshots(lastSnapshot_, cur.snapshot);
    lastSnapshot_ = cur.snapshot;
    if (changes != DisplayChangeFlag::None) {
        Q_EMIT snapshotChanged(lastSnapshot_, changes, true);
    }
}

DisplayChangeFlags EventWatcher::diffSnapshots(const DisplaySnapshot &before,
                                               const DisplaySnapshot &after) {
    DisplayChangeFlags flags = DisplayChangeFlag::None;

    if (before.topologySignature() != after.topologySignature()) {
        flags |= DisplayChangeFlag::TopologyChanged;
    }

    if (before.screenSize != after.screenSize) {
        flags |= DisplayChangeFlag::ModeOrGeometryChanged;
    }

    for (const auto &aOut : after.outputs) {
        const OutputState *bOut = before.findOutputByName(aOut.name);
        if (!bOut) {
            flags |= DisplayChangeFlag::TopologyChanged;
            continue;
        }
        if (bOut->connected != aOut.connected || bOut->active != aOut.active ||
            bOut->persistentMonitorId != aOut.persistentMonitorId) {
            flags |= DisplayChangeFlag::TopologyChanged;
        }
        if (bOut->primary != aOut.primary) {
            flags |= DisplayChangeFlag::PrimaryChanged;
        }
        if (bOut->currentTransform != aOut.currentTransform ||
            bOut->currentFilter != aOut.currentFilter) {
            flags |= DisplayChangeFlag::ScaleChanged;
        }
        if (bOut->physicalSize != aOut.physicalSize ||
            bOut->currentModeId != aOut.currentModeId ||
            std::abs(bOut->refreshHz - aOut.refreshHz) > 0.05 ||
            bOut->rotation != aOut.rotation ||
            bOut->logicalRect != aOut.logicalRect) {
            flags |= DisplayChangeFlag::ModeOrGeometryChanged;
        }
    }

    return flags;
}

} // namespace dscale
