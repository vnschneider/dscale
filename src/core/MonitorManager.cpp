#include "core/MonitorManager.h"

#include <QHash>
#include <algorithm>

namespace dscale {

void MonitorManager::enrichInventory(DisplaySnapshot &snapshot) {
    QHash<QString, int> edidHashCounts;
    QHash<uint64_t, QStringList> crtcOutputs;

    for (const auto &o : snapshot.outputs) {
        if (!o.connected) {
            continue;
        }
        if (o.edid.present && !o.edid.sha256Hash.isEmpty()) {
            edidHashCounts[o.edid.sha256Hash] += 1;
        }
        if (o.active && o.crtcId != 0) {
            crtcOutputs[o.crtcId].append(o.name);
        }
    }

    for (auto &o : snapshot.outputs) {
        o.duplicateEdidAmbiguous = false;
        o.isMirrored = false;
        o.sharesCrtc = false;
        o.mirrorPeers.clear();

        if (!o.connected) {
            o.persistentMonitorId = QStringLiteral("disconnected:%1").arg(o.name);
            continue;
        }

        if (o.edid.present && !o.edid.sha256Hash.isEmpty()) {
            const int count = edidHashCounts.value(o.edid.sha256Hash, 0);
            if (count > 1) {
                o.duplicateEdidAmbiguous = true;
                o.persistentMonitorId =
                    QStringLiteral("edid:%1@%2").arg(o.edid.sha256Hash.left(24), o.name);
            } else {
                o.persistentMonitorId =
                    QStringLiteral("edid:%1").arg(o.edid.sha256Hash.left(24));
            }
        } else {
            o.persistentMonitorId = QStringLiteral("connector:%1").arg(o.name);
        }

        if (o.active && o.crtcId != 0) {
            const QStringList shared = crtcOutputs.value(o.crtcId);
            if (shared.size() > 1) {
                o.sharesCrtc = true;
                o.isMirrored = true;
                for (const QString &peer : shared) {
                    if (peer != o.name && !o.mirrorPeers.contains(peer)) {
                        o.mirrorPeers.append(peer);
                    }
                }
            }
        }
    }

    // Also detect software mirroring (distinct CRTCs placed at overlapping origin / >75% overlap)
    for (size_t i = 0; i < snapshot.outputs.size(); ++i) {
        auto &a = snapshot.outputs[i];
        if (!a.connected || !a.active || a.logicalRect.isEmpty()) {
            continue;
        }
        for (size_t j = i + 1; j < snapshot.outputs.size(); ++j) {
            auto &b = snapshot.outputs[j];
            if (!b.connected || !b.active || b.logicalRect.isEmpty()) {
                continue;
            }
            const QRect inter = a.logicalRect.intersected(b.logicalRect);
            if (!inter.isEmpty()) {
                const qint64 interArea =
                    static_cast<qint64>(inter.width()) * static_cast<qint64>(inter.height());
                const qint64 minArea = std::min(
                    static_cast<qint64>(a.logicalRect.width()) * a.logicalRect.height(),
                    static_cast<qint64>(b.logicalRect.width()) * b.logicalRect.height());
                if (a.logicalRect.topLeft() == b.logicalRect.topLeft() ||
                    (minArea > 0 && interArea * 100 >= minArea * 75)) {
                    a.isMirrored = true;
                    b.isMirrored = true;
                    if (!a.mirrorPeers.contains(b.name)) {
                        a.mirrorPeers.append(b.name);
                    }
                    if (!b.mirrorPeers.contains(a.name)) {
                        b.mirrorPeers.append(a.name);
                    }
                }
            }
        }
    }
}

const OutputState *MonitorManager::matchMonitor(const DisplaySnapshot &snapshot,
                                                const QString &persistentId,
                                                const QString &preferredConnector,
                                                bool *isAmbiguous) {
    if (isAmbiguous) {
        *isAmbiguous = false;
    }

    // 1. Exact persistentMonitorId match
    std::vector<const OutputState *> candidates;
    for (const auto &o : snapshot.outputs) {
        if (!o.connected) {
            continue;
        }
        if (!persistentId.isEmpty() && o.persistentMonitorId == persistentId) {
            candidates.push_back(&o);
        }
    }
    if (candidates.size() == 1) {
        if (candidates[0]->duplicateEdidAmbiguous && preferredConnector.isEmpty()) {
            if (isAmbiguous) {
                *isAmbiguous = true;
            }
            return nullptr;
        }
        return candidates[0];
    }

    // 2. Prefix match when duplicate EDID added "@connector" suffix
    if (persistentId.startsWith(QStringLiteral("edid:")) && !persistentId.contains(QLatin1Char('@'))) {
        candidates.clear();
        for (const auto &o : snapshot.outputs) {
            if (!o.connected) {
                continue;
            }
            if (o.persistentMonitorId.startsWith(persistentId + QLatin1Char('@'))) {
                candidates.push_back(&o);
            }
        }
        if (candidates.size() > 1) {
            for (const auto *cand : candidates) {
                if (!preferredConnector.isEmpty() && cand->name == preferredConnector) {
                    return cand;
                }
            }
            if (isAmbiguous) {
                *isAmbiguous = true;
            }
            return nullptr;
        }
        if (candidates.size() == 1) {
            return candidates[0];
        }
    }

    // 3. Fallback to connector-only identity ONLY if profile entry itself was connector-based
    if (persistentId.startsWith(QStringLiteral("connector:"))) {
        const QString conn = persistentId.mid(10);
        for (const auto &o : snapshot.outputs) {
            if (o.connected && o.name == conn) {
                return &o;
            }
        }
    }

    return nullptr;
}

} // namespace dscale
