#include "backend/MockDisplayBackend.h"

#include "core/LayoutManager.h"
#include "core/MonitorManager.h"

#include <QDateTime>
#include <QFile>
#include <QJsonDocument>
#include <QSaveFile>

namespace dscale {

MockDisplayBackend::MockDisplayBackend(const DisplaySnapshot &initialSnapshot,
                                       const QString &sharedStateFilePath,
                                       QObject *parent)
    : DisplayBackend(parent),
      snapshot_(initialSnapshot),
      sharedStateFilePath_(sharedStateFilePath) {
    MonitorManager::enrichInventory(snapshot_);
    if (!sharedStateFilePath_.isEmpty()) {
        if (QFile::exists(sharedStateFilePath_)) {
            bool ok = false;
            const DisplaySnapshot loaded = loadStateFile(sharedStateFilePath_, &ok);
            if (ok) {
                snapshot_ = loaded;
                MonitorManager::enrichInventory(snapshot_);
            }
        } else {
            saveStateFile(sharedStateFilePath_, snapshot_);
        }
    }
}

SessionKind MockDisplayBackend::detectSessionKind() const {
    return snapshot_.sessionKind;
}

bool MockDisplayBackend::canModifyDisplay(QString *reasonOut) const {
    if (snapshot_.sessionKind == SessionKind::X11Native) {
        return true;
    }
    if (reasonOut) {
        *reasonOut = QStringLiteral("Sessão simulada não é X11 nativa.");
    }
    return false;
}

SnapshotReadResult MockDisplayBackend::readSnapshot(bool /*forceHardwareProbe*/) {
    if (!sharedStateFilePath_.isEmpty() && QFile::exists(sharedStateFilePath_)) {
        bool ok = false;
        const DisplaySnapshot loaded = loadStateFile(sharedStateFilePath_, &ok);
        if (ok) {
            snapshot_ = loaded;
        }
    }
    snapshot_.capturedAtMs = QDateTime::currentMSecsSinceEpoch();
    MonitorManager::enrichInventory(snapshot_);
    return {ResultStatus::success(), snapshot_};
}

ResultStatus MockDisplayBackend::startEventMonitoring() {
    monitoring_ = true;
    return ResultStatus::success();
}

void MockDisplayBackend::stopEventMonitoring() {
    monitoring_ = false;
}

ResultStatus MockDisplayBackend::applyPlan(const ApplyPlan &plan) {
    ++applyCallCount_;

    QString reason;
    if (!canModifyDisplay(&reason)) {
        return ResultStatus::failure(ErrorCode::NotX11Session, reason);
    }

    const SnapshotReadResult cur = readSnapshot(false);
    if (!plan.topologySignature.isEmpty() &&
        cur.snapshot.topologySignature() != plan.topologySignature) {
        return ResultStatus::failure(ErrorCode::TopologyChangedMidTransaction,
                                     QStringLiteral("Topologia mudou antes de applyPlan."));
    }

    for (size_t idx = 0; idx < plan.crtcOps.size(); ++idx) {
        if (failOnCrtcIndex_ >= 0 && static_cast<int>(idx) == failOnCrtcIndex_) {
            // Persist partial mutation to simulate real XRandR non-atomic mid-sequence failure!
            if (!sharedStateFilePath_.isEmpty()) {
                saveStateFile(sharedStateFilePath_, snapshot_);
            }
            return ResultStatus::failure(
                ErrorCode::ApplyFailed,
                QStringLiteral("Falha parcial simulada no CRTC #%1.").arg(idx));
        }

        const auto &op = plan.crtcOps[idx];
        for (auto &out : snapshot_.outputs) {
            if (out.active && out.crtcId == op.crtcId) {
                out.currentModeId = op.modeId;
                for (auto &mode : out.modes) {
                    mode.current = mode.id == op.modeId;
                    if (mode.current) {
                        out.physicalSize = {mode.width, mode.height};
                        out.refreshHz = mode.refreshHz;
                    }
                }
                out.logicalRect = op.targetLogicalRect;
                out.currentTransform = op.targetTransform;
                out.pendingTransform = op.targetTransform;
                out.currentFilter = op.filter;
                out.pendingFilter = op.filter;
                out.hasPendingTransform = false;
                out.panning = op.targetPanning;
                out.scaleInfo = ScaleMath::classifyMatrix(out.currentTransform);
            }
        }
    }

    snapshot_.screenSize = plan.targetScreenSize;
    MonitorManager::enrichInventory(snapshot_);
    if (!sharedStateFilePath_.isEmpty()) {
        saveStateFile(sharedStateFilePath_, snapshot_);
    }
    if (monitoring_) {
        Q_EMIT rawDisplayEvent();
    }
    return ResultStatus::success();
}

ResultStatus MockDisplayBackend::restoreSnapshot(const DisplaySnapshot &savedSnapshot) {
    ++restoreCallCount_;
    // Disable failure injection during restore unless explicitly re-armed
    const int savedFail = failOnCrtcIndex_;
    failOnCrtcIndex_ = -1;

    const SnapshotReadResult live = readSnapshot(false);
    const PlanOutcome planOut = LayoutManager::buildSafeRollbackPlan(savedSnapshot, live.snapshot);
    if (!planOut.status.ok()) {
        failOnCrtcIndex_ = savedFail;
        return planOut.status;
    }

    const ResultStatus res = applyPlan(planOut.plan);
    failOnCrtcIndex_ = savedFail;
    return res;
}

void MockDisplayBackend::setSnapshot(const DisplaySnapshot &snapshot, bool emitEvent) {
    snapshot_ = snapshot;
    MonitorManager::enrichInventory(snapshot_);
    if (!sharedStateFilePath_.isEmpty()) {
        saveStateFile(sharedStateFilePath_, snapshot_);
    }
    if (emitEvent && monitoring_) {
        Q_EMIT rawDisplayEvent();
    }
}

void MockDisplayBackend::setFailOnCrtcIndex(int failIndex) {
    failOnCrtcIndex_ = failIndex;
}

DisplaySnapshot MockDisplayBackend::loadStateFile(const QString &path, bool *ok) {
    if (ok) *ok = false;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        return {};
    }
    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return {};
    }
    if (ok) *ok = true;
    return DisplaySnapshot::fromJson(doc.object());
}

bool MockDisplayBackend::saveStateFile(const QString &path, const DisplaySnapshot &snapshot) {
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        return false;
    }
    const QJsonDocument doc(snapshot.toJson(true));
    f.write(doc.toJson(QJsonDocument::Indented));
    return f.commit();
}

} // namespace dscale
