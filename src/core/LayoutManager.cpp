#include "core/LayoutManager.h"

#include <QCoreApplication>
#include <algorithm>
#include <cmath>
#include <limits>

namespace dscale {

namespace {

enum class RelativeRelation {
    RightOf,
    LeftOf,
    Below,
    Above
};

struct MonitorNode {
    OutputState state;
    Matrix3x3 targetMatrix;
    QString targetFilter;
    int targetPercent{100};
    QSize newLogicalSize;
    QRect newRect;
    bool placed{false};
};

// A shared corner alone is not a traversable edge for the pointer.
bool allScreensReachable(const std::vector<MonitorNode> &nodes) {
    std::vector<bool> visited(nodes.size(), false);
    std::vector<size_t> queue{0};
    visited[0] = true;
    for (size_t i = 0; i < queue.size(); ++i) {
        const auto &r = nodes[queue[i]].newRect;
        for (size_t j = 0; j < nodes.size(); ++j) {
            if (!visited[j] && (r.adjusted(-1, 0, 1, 0).intersects(nodes[j].newRect) ||
                                r.adjusted(0, -1, 0, 1).intersects(nodes[j].newRect))) {
                visited[j] = true;
                queue.push_back(j);
            }
        }
    }
    return queue.size() == nodes.size();
}

double rectEdgeDistance(const QRect &a, const QRect &b) {
    int dx = 0;
    if (b.left() > a.left() + a.width()) {
        dx = b.left() - (a.left() + a.width());
    } else if (a.left() > b.left() + b.width()) {
        dx = a.left() - (b.left() + b.width());
    }

    int dy = 0;
    if (b.top() > a.top() + a.height()) {
        dy = b.top() - (a.top() + a.height());
    } else if (a.top() > b.top() + b.height()) {
        dy = a.top() - (b.top() + b.height());
    }

    return std::hypot(static_cast<double>(dx), static_cast<double>(dy));
}

RelativeRelation classifyRelation(const QRect &anchor, const QRect &target) {
    // Check clear side separation first (with 4px tolerance for rounding)
    const int aRight = anchor.x() + anchor.width();
    const int aBottom = anchor.y() + anchor.height();
    const int tRight = target.x() + target.width();
    const int tBottom = target.y() + target.height();

    const int sepRight = target.x() - aRight;
    const int sepLeft = anchor.x() - tRight;
    const int sepBelow = target.y() - aBottom;
    const int sepAbove = anchor.y() - tBottom;

    // Pick whichever side has >= -4 separation and minimal absolute gap, breaking ties by center vector
    struct Candidate {
        RelativeRelation rel;
        int sep;
    };
    std::vector<Candidate> valid;
    if (sepRight >= -4) valid.push_back({RelativeRelation::RightOf, sepRight});
    if (sepLeft >= -4) valid.push_back({RelativeRelation::LeftOf, sepLeft});
    if (sepBelow >= -4) valid.push_back({RelativeRelation::Below, sepBelow});
    if (sepAbove >= -4) valid.push_back({RelativeRelation::Above, sepAbove});

    if (!valid.empty()) {
        std::sort(valid.begin(), valid.end(), [](const Candidate &c1, const Candidate &c2) {
            return std::abs(c1.sep) < std::abs(c2.sep);
        });
        return valid.front().rel;
    }

    // Fallback by center-to-center vector
    const double dx = target.center().x() - anchor.center().x();
    const double dy = target.center().y() - anchor.center().y();
    if (std::abs(dx) >= std::abs(dy)) {
        return (dx >= 0.0) ? RelativeRelation::RightOf : RelativeRelation::LeftOf;
    }
    return (dy >= 0.0) ? RelativeRelation::Below : RelativeRelation::Above;
}

int computeCrossAxisCoord(int origAnchorPos,
                          int origAnchorLen,
                          int origTargetPos,
                          int origTargetLen,
                          int newAnchorPos,
                          int newAnchorLen,
                          int newTargetLen) {
    // Preserve exact alignment conventions (top/left, bottom/right, center), otherwise
    // preserve exact offset clamped so at least 64px of border remains shared for cursor crossing.
    if (origTargetPos == origAnchorPos) {
        return newAnchorPos;
    }
    if (origTargetPos + origTargetLen == origAnchorPos + origAnchorLen) {
        return newAnchorPos + newAnchorLen - newTargetLen;
    }
    const int origAnchorCenter2 = 2 * origAnchorPos + origAnchorLen;
    const int origTargetCenter2 = 2 * origTargetPos + origTargetLen;
    if (std::abs(origAnchorCenter2 - origTargetCenter2) <= 4) {
        return newAnchorPos + (newAnchorLen - newTargetLen) / 2;
    }

    int candidate = newAnchorPos + (origTargetPos - origAnchorPos);
    const int minOverlap = std::min({64, newAnchorLen, newTargetLen});
    const int minAllowed = newAnchorPos - newTargetLen + minOverlap;
    const int maxAllowed = newAnchorPos + newAnchorLen - minOverlap;
    if (minAllowed <= maxAllowed) {
        candidate = std::clamp(candidate, minAllowed, maxAllowed);
    }
    return candidate;
}

void computeTopologyPreservingLayout(std::vector<MonitorNode> &nodes) {
    if (nodes.empty()) {
        return;
    }
    if (nodes.size() == 1) {
        nodes[0].newRect = QRect(QPoint(0, 0), nodes[0].newLogicalSize);
        nodes[0].placed = true;
        return;
    }

    // Pick top-leftmost active monitor as anchor
    size_t anchorIdx = 0;
    for (size_t i = 1; i < nodes.size(); ++i) {
        const QRect &ra = nodes[anchorIdx].state.logicalRect;
        const QRect &ri = nodes[i].state.logicalRect;
        if (ri.x() < ra.x() || (ri.x() == ra.x() && ri.y() < ra.y())) {
            anchorIdx = i;
        }
    }

    nodes[anchorIdx].newRect =
        QRect(nodes[anchorIdx].state.logicalRect.topLeft(), nodes[anchorIdx].newLogicalSize);
    nodes[anchorIdx].placed = true;
    size_t placedCount = 1;

    while (placedCount < nodes.size()) {
        double bestDist = std::numeric_limits<double>::max();
        size_t bestPlaced = 0;
        size_t bestUnplaced = 0;

        for (size_t p = 0; p < nodes.size(); ++p) {
            if (!nodes[p].placed) continue;
            for (size_t u = 0; u < nodes.size(); ++u) {
                if (nodes[u].placed) continue;
                const double d =
                    rectEdgeDistance(nodes[p].state.logicalRect, nodes[u].state.logicalRect);
                if (d < bestDist) {
                    bestDist = d;
                    bestPlaced = p;
                    bestUnplaced = u;
                }
            }
        }

        const auto &A = nodes[bestPlaced];
        auto &B = nodes[bestUnplaced];
        const QRect origA = A.state.logicalRect;
        const QRect origB = B.state.logicalRect;
        const RelativeRelation rel = classifyRelation(origA, origB);

        int newX = 0;
        int newY = 0;
        switch (rel) {
        case RelativeRelation::RightOf: {
            const int gapX = std::max(0, origB.x() - (origA.x() + origA.width()));
            newX = A.newRect.x() + A.newRect.width() + gapX;
            newY = computeCrossAxisCoord(origA.y(), origA.height(), origB.y(), origB.height(),
                                         A.newRect.y(), A.newRect.height(), B.newLogicalSize.height());
            break;
        }
        case RelativeRelation::LeftOf: {
            const int gapX = std::max(0, origA.x() - (origB.x() + origB.width()));
            newX = A.newRect.x() - gapX - B.newLogicalSize.width();
            newY = computeCrossAxisCoord(origA.y(), origA.height(), origB.y(), origB.height(),
                                         A.newRect.y(), A.newRect.height(), B.newLogicalSize.height());
            break;
        }
        case RelativeRelation::Below: {
            const int gapY = std::max(0, origB.y() - (origA.y() + origA.height()));
            newY = A.newRect.y() + A.newRect.height() + gapY;
            newX = computeCrossAxisCoord(origA.x(), origA.width(), origB.x(), origB.width(),
                                         A.newRect.x(), A.newRect.width(), B.newLogicalSize.width());
            break;
        }
        case RelativeRelation::Above: {
            const int gapY = std::max(0, origA.y() - (origB.y() + origB.height()));
            newY = A.newRect.y() - gapY - B.newLogicalSize.height();
            newX = computeCrossAxisCoord(origA.x(), origA.width(), origB.x(), origB.width(),
                                         A.newRect.x(), A.newRect.width(), B.newLogicalSize.width());
            break;
        }
        }

        B.newRect = QRect(QPoint(newX, newY), B.newLogicalSize);

        // Ensure B does not overlap any already-placed monitor (important for 3+ monitors in L/grid)
        for (int pass = 0; pass < 8; ++pass) {
            bool anyOverlap = false;
            for (size_t p = 0; p < nodes.size(); ++p) {
                if (!nodes[p].placed) continue;
                const QRect inter = B.newRect.intersected(nodes[p].newRect);
                if (!inter.isEmpty()) {
                    anyOverlap = true;
                    const RelativeRelation fixRel =
                        classifyRelation(nodes[p].state.logicalRect, B.state.logicalRect);
                    if (fixRel == RelativeRelation::RightOf) {
                        B.newRect.moveLeft(nodes[p].newRect.x() + nodes[p].newRect.width());
                    } else if (fixRel == RelativeRelation::LeftOf) {
                        B.newRect.moveLeft(nodes[p].newRect.x() - B.newRect.width());
                    } else if (fixRel == RelativeRelation::Below) {
                        B.newRect.moveTop(nodes[p].newRect.y() + nodes[p].newRect.height());
                    } else {
                        B.newRect.moveTop(nodes[p].newRect.y() - B.newRect.height());
                    }
                }
            }
            if (!anyOverlap) break;
        }

        B.placed = true;
        ++placedCount;
    }

    // Normalize bounding box so minimum X and minimum Y are both 0
    int minX = std::numeric_limits<int>::max();
    int minY = std::numeric_limits<int>::max();
    for (const auto &n : nodes) {
        minX = std::min(minX, n.newRect.x());
        minY = std::min(minY, n.newRect.y());
    }
    for (auto &n : nodes) {
        n.newRect.translate(-minX, -minY);
    }
}

} // namespace

PlanOutcome LayoutManager::buildScalePlan(const DisplaySnapshot &current,
                                          const QMap<QString, int> &requestedScalesByOutputName,
                                          bool allowOverwriteCustomMatrix,
                                          const LayoutDraft &layout) {
    PlanOutcome out;

    if (current.sessionKind == SessionKind::Wayland ||
        current.sessionKind == SessionKind::XWayland) {
        out.status = ResultStatus::failure(
            ErrorCode::NotX11Session,
            QCoreApplication::translate(
                "LayoutManager",
                "Sessão Wayland/XWayland detectada. A transformação por saída via XRandR é "
                "exclusiva para sessões X11 nativas."));
        return out;
    }

    // Validate every explicitly requested output first
    for (auto it = requestedScalesByOutputName.cbegin(); it != requestedScalesByOutputName.cend(); ++it) {
        const QString &outName = it.key();
        const int percent = it.value();

        if (percent < kMinScalePercent || percent > kMaxScalePercent) {
            out.status = ResultStatus::failure(
                ErrorCode::ScaleOutOfRange,
                QCoreApplication::translate(
                    "LayoutManager",
                    "Escala inválida (%1%) para %2. Use um valor entre %3% e %4%.")
                    .arg(percent)
                    .arg(outName)
                    .arg(kMinScalePercent)
                    .arg(kMaxScalePercent));
            return out;
        }

        const OutputState *found = current.findOutputByName(outName);
        if (!found) {
            out.status = ResultStatus::failure(
                ErrorCode::OutputNotFound,
                QCoreApplication::translate("LayoutManager", "Monitor '%1' não encontrado.")
                    .arg(outName));
            return out;
        }

        if (!found->connected || !found->active) {
            out.status = ResultStatus::failure(
                ErrorCode::OutputInactiveOrDisconnected,
                QCoreApplication::translate(
                    "LayoutManager",
                    "A saída '%1' está desconectada ou desativada e não receberá alterações.")
                    .arg(outName));
            return out;
        }

        if (found->sharesCrtc || found->isMirrored) {
            // Check if mirror peers are receiving an incompatible independent scale
            if (found->sharesCrtc) {
                out.status = ResultStatus::failure(
                    ErrorCode::MirroredOutputUnsupported,
                    QCoreApplication::translate(
                        "LayoutManager",
                        "A saída '%1' compartilha CRTC em modo espelhado com (%2). Escala "
                        "independente não é possível em CRTC compartilhado.")
                        .arg(outName, found->mirrorPeers.join(QStringLiteral(", "))));
                return out;
            }
            out.status = ResultStatus::failure(
                ErrorCode::MirroredOutputUnsupported,
                QCoreApplication::translate(
                    "LayoutManager",
                    "A saída '%1' está espelhada com (%2). Desative o espelhamento antes de "
                    "aplicar escalas independentes.")
                    .arg(outName, found->mirrorPeers.join(QStringLiteral(", "))));
            return out;
        }

        if (!allowOverwriteCustomMatrix && found->scaleInfo.kind == ScaleKind::CustomMatrix) {
            out.status = ResultStatus::failure(
                ErrorCode::CustomTransformProtected,
                QCoreApplication::translate(
                    "LayoutManager",
                    "A saída '%1' possui uma matriz de transformação personalizada ativa. "
                    "Confirme explicitamente antes de substituí-la.")
                    .arg(outName));
            return out;
        }
    }

    const std::vector<OutputState> activeOuts = current.activeOutputs();
    if (activeOuts.empty()) {
        out.status = ResultStatus::failure(
            ErrorCode::OutputInactiveOrDisconnected,
            QCoreApplication::translate("LayoutManager", "Nenhum monitor ativo detectado na sessão X11."));
        return out;
    }

    std::vector<MonitorNode> nodes;
    nodes.reserve(activeOuts.size());

    if (!layout.isEmpty() && layout.topologySignature != current.topologySignature()) {
        out.status = ResultStatus::failure(ErrorCode::TopologyChangedMidTransaction,
            QCoreApplication::translate("LayoutManager", "A disposição das telas mudou. Refaça a prévia."));
        return out;
    }
    for (auto it = layout.modes.cbegin(); it != layout.modes.cend(); ++it) {
        const auto *output = current.findOutputByName(it.key());
        const auto *mode = output ? output->findMode(it.value()) : nullptr;
        if (!output || !output->connected || !output->active || !mode || !mode->id ||
            mode->width <= 0 || mode->height <= 0) {
            out.status = ResultStatus::failure(ErrorCode::LayoutOverlapOrInvalid,
                QCoreApplication::translate("LayoutManager", "Modo de vídeo indisponível para %1.").arg(it.key()));
            return out;
        }
    }
    uint64_t primaryId = 0;
    for (const auto &o : activeOuts) {
        if (o.primary) {
            primaryId = o.outputId;
        }

        // If unmentioned outputs share a CRTC (already existing hardware clone untouched by request),
        // deduplicate by crtcId so we don't emit duplicate CRTC operations.
        bool crtcAlreadyAdded = false;
        for (const auto &existing : nodes) {
            if (existing.state.crtcId != 0 && existing.state.crtcId == o.crtcId) {
                crtcAlreadyAdded = true;
                break;
            }
        }
        if (crtcAlreadyAdded) {
            continue;
        }

        MonitorNode node;
        node.state = o;

        if (requestedScalesByOutputName.contains(o.name)) {
            node.targetPercent = requestedScalesByOutputName.value(o.name);
            node.targetMatrix = Matrix3x3::fromScalePercent(node.targetPercent);
            node.targetFilter =
                (node.targetPercent == 100) ? QStringLiteral("bilinear") : QStringLiteral("bilinear");
            if (node.targetPercent < 100) {
                out.plan.warnings << QCoreApplication::translate(
                    "LayoutManager",
                    "%1 em %2%: aumenta a área lógica por supersampling (pode exigir maior uso de GPU).")
                    .arg(o.name)
                    .arg(node.targetPercent);
            } else if (node.targetPercent > 100) {
                out.plan.warnings << QCoreApplication::translate(
                    "LayoutManager",
                    "%1 em %2%: reduz a área lógica por interpolação XRandR (não equivale a DPI nativo).")
                    .arg(o.name)
                    .arg(node.targetPercent);
            }
        } else {
            node.targetMatrix = o.currentTransform;
            node.targetFilter = o.currentFilter.isEmpty() ? QStringLiteral("bilinear") : o.currentFilter;
            node.targetPercent = (o.scaleInfo.kind == ScaleKind::UniformPercent)
                                     ? o.scaleInfo.scalePercent
                                     : 100;
        }

        if (layout.modes.contains(o.name)) {
            const auto *mode = o.findMode(layout.modes.value(o.name));
            node.state.currentModeId = mode->id;
            node.state.physicalSize = QSize(mode->width, mode->height);
        }
        node.newLogicalSize =
            ScaleMath::computeLogicalSize(node.state.physicalSize, o.rotation, node.targetMatrix);
        if (node.newLogicalSize.width() <= 0 || node.newLogicalSize.height() <= 0) {
            out.status = ResultStatus::failure(
                ErrorCode::LayoutOverlapOrInvalid,
                QCoreApplication::translate("LayoutManager",
                                            "Dimensão lógica calculada inválida para '%1'.")
                    .arg(o.name));
            return out;
        }

        nodes.push_back(std::move(node));
    }

    // If all active monitors are mirrored on distinct CRTCs and NONE of the mirrored outputs were
    // modified, preserve their exact positions; otherwise compute topology-preserving layout.
    bool anyMirroredUntouched = false;
    for (const auto &n : nodes) {
        if (n.state.isMirrored) {
            anyMirroredUntouched = true;
            break;
        }
    }

    const bool positioning = !layout.placements.isEmpty();
    if (!layout.isEmpty() && (anyMirroredUntouched || nodes.size() != activeOuts.size())) {
        out.status = ResultStatus::failure(ErrorCode::MirroredOutputUnsupported,
            QCoreApplication::translate("LayoutManager", "Desative o espelhamento antes de mover as telas."));
        return out;
    }
    const bool sameSizes = std::all_of(nodes.begin(), nodes.end(), [](const MonitorNode &n) {
        return n.newLogicalSize == n.state.logicalRect.size();
    });
    if (requestedScalesByOutputName.isEmpty() &&
        ((layout.modes.isEmpty() && (positioning || anyMirroredUntouched)) ||
         (!layout.modes.isEmpty() && sameSizes))) {
        for (auto &n : nodes) {
            n.newRect = QRect(n.state.logicalRect.topLeft(), n.newLogicalSize);
            n.placed = true;
        }
    } else {
        computeTopologyPreservingLayout(nodes);
    }

    if (positioning) {
        QMap<QString, MonitorNode *> byName;
        for (auto &node : nodes) byName.insert(node.state.name, &node);
        for (const auto &placement : layout.placements) {
            auto *moving = byName.value(placement.output);
            const auto *anchor = byName.value(placement.anchor);
            if (!moving || !anchor || moving == anchor) {
                out.status = ResultStatus::failure(ErrorCode::LayoutOverlapOrInvalid,
                    QCoreApplication::translate("LayoutManager", "Selecione duas telas ativas diferentes."));
                return out;
            }
            QRect &r = moving->newRect;
            const QRect &a = anchor->newRect;
            if (placement.edge == Qt::LeftEdge || placement.edge == Qt::RightEdge) {
                if (r.bottom() < a.top() || r.top() > a.bottom()) r.moveTop(a.top());
                r.moveLeft(placement.edge == Qt::LeftEdge ? a.left() - r.width() : a.right() + 1);
            } else {
                if (r.right() < a.left() || r.left() > a.right()) r.moveLeft(a.left());
                r.moveTop(placement.edge == Qt::TopEdge ? a.top() - r.height() : a.bottom() + 1);
            }
        }
        QRect bounds;
        for (const auto &node : nodes) bounds |= node.newRect;
        for (auto &node : nodes) node.newRect.translate(-bounds.topLeft());
        for (size_t i = 0; i < nodes.size(); ++i) {
            for (size_t j = 0; j < i; ++j) {
                if (nodes[i].newRect.intersects(nodes[j].newRect)) {
                    out.status = ResultStatus::failure(ErrorCode::LayoutOverlapOrInvalid,
                        QCoreApplication::translate("LayoutManager", "A disposição proposta sobrepõe telas."));
                    return out;
                }
            }
        }
    }

    if (positioning && !allScreensReachable(nodes)) {
        out.status = ResultStatus::failure(ErrorCode::LayoutOverlapOrInvalid,
            QCoreApplication::translate("LayoutManager", "Uma tela ficaria isolada. Mova primeiro outra tela."));
        return out;
    }
    int targetFbW = 0;
    int targetFbH = 0;
    for (const auto &n : nodes) {
        targetFbW = std::max(targetFbW, n.newRect.x() + n.newRect.width());
        targetFbH = std::max(targetFbH, n.newRect.y() + n.newRect.height());
    }

    targetFbW = std::max(targetFbW, current.minScreenSize.width());
    targetFbH = std::max(targetFbH, current.minScreenSize.height());

    if (targetFbW > current.maxScreenSize.width() || targetFbH > current.maxScreenSize.height()) {
        out.status = ResultStatus::failure(
            ErrorCode::FramebufferLimitExceeded,
            QCoreApplication::translate(
                "LayoutManager",
                "O framebuffer calculado (%1 × %2) excede o limite máximo da GPU/XRandR (%3 × %4).")
                .arg(targetFbW)
                .arg(targetFbH)
                .arg(current.maxScreenSize.width())
                .arg(current.maxScreenSize.height()));
        return out;
    }

    const int curW = std::max(current.screenSize.width(), targetFbW);
    const int curH = std::max(current.screenSize.height(), targetFbH);
    if (curW > current.maxScreenSize.width() || curH > current.maxScreenSize.height()) {
        out.status = ResultStatus::failure(
            ErrorCode::FramebufferLimitExceeded,
            QCoreApplication::translate(
                "LayoutManager",
                "O envelope transicional de framebuffer (%1 × %2) excede o limite máximo (%3 × %4).")
                .arg(curW)
                .arg(curH)
                .arg(current.maxScreenSize.width())
                .arg(current.maxScreenSize.height()));
        return out;
    }

    out.plan.currentScreenSize = current.screenSize;
    out.plan.envelopeScreenSize = {curW, curH};
    out.plan.targetScreenSize = {targetFbW, targetFbH};
    out.plan.primaryOutputId = primaryId;
    out.plan.topologySignature = current.topologySignature();

    for (const auto &n : nodes) {
        CrtcOperation op;
        op.crtcId = n.state.crtcId;
        // Collect all outputs currently bound to this CRTC
        for (const auto &ao : activeOuts) {
            if (ao.crtcId == n.state.crtcId) {
                op.outputIds.push_back(ao.outputId);
                op.outputNames.append(ao.name);
            }
        }
        op.modeId = n.state.currentModeId;
        op.rotation = n.state.rotation;
        op.targetLogicalRect = n.newRect;
        op.targetTransform = n.targetMatrix;
        op.filter = n.targetFilter;
        // Clear stale panning when changing scale so cursor is never trapped in old panning box;
        // preserve untouched panning only if output was not modified.
        if (requestedScalesByOutputName.contains(n.state.name) || layout.modes.contains(n.state.name) ||
            (!layout.isEmpty() && n.newRect.topLeft() != n.state.logicalRect.topLeft())) {
            op.targetPanning = PanningInfo{};
        } else {
            op.targetPanning = n.state.panning;
        }
        op.targetScalePercent = n.targetPercent;
        out.plan.crtcOps.push_back(std::move(op));
    }

    out.status = ResultStatus::success();
    return out;
}

PlanOutcome LayoutManager::buildSafeRollbackPlan(const DisplaySnapshot &savedSnapshot,
                                                 const DisplaySnapshot &liveSnapshot) {
    PlanOutcome out;

    if (liveSnapshot.sessionKind == SessionKind::Wayland ||
        liveSnapshot.sessionKind == SessionKind::XWayland) {
        out.status = ResultStatus::failure(
            ErrorCode::NotX11Session,
            QCoreApplication::translate("LayoutManager", "Sessão Wayland/XWayland não suporta rollback XRandR."));
        return out;
    }

    const auto liveActive = liveSnapshot.activeOutputs();
    if (liveActive.empty()) {
        out.status = ResultStatus::failure(
            ErrorCode::OutputInactiveOrDisconnected,
            QCoreApplication::translate("LayoutManager", "Nenhuma saída ativa disponível para restauração."));
        return out;
    }

    // Fast path: topology is identical -> restore exact snapshot geometry, matrices, panning, and FB!
    if (savedSnapshot.topologySignature() == liveSnapshot.topologySignature()) {
        int envW = std::max(liveSnapshot.screenSize.width(), savedSnapshot.screenSize.width());
        int envH = std::max(liveSnapshot.screenSize.height(), savedSnapshot.screenSize.height());

        out.plan.currentScreenSize = liveSnapshot.screenSize;
        out.plan.envelopeScreenSize = {envW, envH};
        out.plan.targetScreenSize = savedSnapshot.screenSize;
        out.plan.topologySignature = liveSnapshot.topologySignature();

        std::vector<uint64_t> seenCrtcs;
        for (const auto &savedOut : savedSnapshot.outputs) {
            if (!savedOut.connected || !savedOut.active) {
                continue;
            }
            if (savedOut.primary) {
                out.plan.primaryOutputId = savedOut.outputId;
            }
            if (std::find(seenCrtcs.begin(), seenCrtcs.end(), savedOut.crtcId) != seenCrtcs.end()) {
                continue;
            }
            seenCrtcs.push_back(savedOut.crtcId);

            CrtcOperation op;
            op.crtcId = savedOut.crtcId;
            for (const auto &peer : savedSnapshot.outputs) {
                if (peer.connected && peer.active && peer.crtcId == savedOut.crtcId) {
                    op.outputIds.push_back(peer.outputId);
                    op.outputNames.append(peer.name);
                }
            }
            op.modeId = savedOut.currentModeId;
            op.rotation = savedOut.rotation;
            op.targetLogicalRect = savedOut.logicalRect;
            op.targetTransform = savedOut.currentTransform;
            op.filter = savedOut.currentFilter.isEmpty() ? QStringLiteral("bilinear") : savedOut.currentFilter;
            op.targetPanning = savedOut.panning;
            op.targetScalePercent = savedOut.scaleInfo.scalePercent;
            out.plan.crtcOps.push_back(std::move(op));
        }
        out.status = ResultStatus::success();
        return out;
    }

    // Hotplug occurred during confirmation! Never restore disconnected outputs blindly and never
    // leave all screens disabled. For every currently active output that existed in savedSnapshot,
    // restore its saved scale percentage (or 100% fallback), while preserving new outputs as-is.
    QMap<QString, int> safeScales;
    LayoutDraft safeLayout;
    safeLayout.topologySignature = liveSnapshot.topologySignature();
    for (const auto &liveOut : liveActive) {
        const OutputState *savedMatch = nullptr;
        if (!liveOut.persistentMonitorId.isEmpty()) {
            savedMatch = savedSnapshot.findOutputByPersistentId(liveOut.persistentMonitorId);
        }
        if (savedMatch && savedMatch->active && !liveOut.isMirrored && !liveOut.sharesCrtc &&
            liveOut.currentModeId != savedMatch->currentModeId && liveOut.findMode(savedMatch->currentModeId)) {
            safeLayout.modes.insert(liveOut.name, savedMatch->currentModeId);
        }
        if (!savedMatch) {
            savedMatch = savedSnapshot.findOutputByName(liveOut.name);
        }
        if (savedMatch && savedMatch->active &&
            savedMatch->scaleInfo.kind == ScaleKind::UniformPercent) {
            safeScales[liveOut.name] =
                std::clamp(savedMatch->scaleInfo.scalePercent, kMinScalePercent, kMaxScalePercent);
        } else if (!liveOut.isMirrored) {
            safeScales[liveOut.name] = 100;
        }
    }

    out = buildScalePlan(liveSnapshot, safeScales, true, safeLayout);
    if (!out.status.ok() && !safeLayout.isEmpty()) {
        // The old mode may not fit the new topology. Prefer a usable scale-only recovery.
        out = buildScalePlan(liveSnapshot, safeScales, true);
    }
    out.plan.warnings << QCoreApplication::translate(
        "LayoutManager",
        "Topologia mudou durante a confirmação (hotplug). Rollback parcial seguro aplicado às telas ativas.");
    return out;
}

} // namespace dscale
