#include "ui/MonitorCanvasWidget.h"

#include <DGuiApplicationHelper>
#include <DPaletteHelper>

#include <QKeyEvent>
#include <QApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>
#include <algorithm>
#include <cmath>
#include <limits>

DGUI_USE_NAMESPACE
DWIDGET_USE_NAMESPACE

namespace dscale {

MonitorCanvasWidget::MonitorCanvasWidget(QWidget *parent) : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setAccessibleName(tr("Mapa proporcional de monitores"));
    setAccessibleDescription(
        tr("Exibe a disposição geométrica real das telas conectadas. Use clique, Tab ou setas do teclado para selecionar um monitor."));
}

void MonitorCanvasWidget::setSnapshotAndPending(const DisplaySnapshot &snapshot,
                                                const QMap<QString, int> &pendingScales,
                                                const QString &selectedOutputName) {
    if (snapshot.topologySignature() != snapshot_.topologySignature()) {
        dragSource_.clear();
        keyboardSource_.clear();
        dragging_ = false;
    }
    snapshot_ = snapshot;
    pendingScales_ = pendingScales;
    selectedOutputName_ = selectedOutputName;
    rebuildLayoutRects();
    update();
}

void MonitorCanvasWidget::rebuildLayoutRects() {
    hitItems_.clear();

    std::vector<OutputState> activeOuts;
    std::vector<OutputState> inactiveConnected;
    for (const auto &o : snapshot_.outputs) {
        if (!o.connected) continue;
        if (o.active && !o.logicalRect.isEmpty()) {
            activeOuts.push_back(o);
        } else {
            inactiveConnected.push_back(o);
        }
    }

    const QRectF area = rect().adjusted(20, 16, -20, inactiveConnected.empty() ? -18 : -44);
    if (area.width() <= 40 || area.height() <= 40) {
        return;
    }

    if (!activeOuts.empty()) {
        int minX = std::numeric_limits<int>::max();
        int minY = std::numeric_limits<int>::max();
        int maxX = std::numeric_limits<int>::min();
        int maxY = std::numeric_limits<int>::min();

        for (const auto &o : activeOuts) {
            minX = std::min(minX, o.logicalRect.x());
            minY = std::min(minY, o.logicalRect.y());
            maxX = std::max(maxX, o.logicalRect.x() + o.logicalRect.width());
            maxY = std::max(maxY, o.logicalRect.y() + o.logicalRect.height());
        }

        const double totalW = std::max(1, maxX - minX);
        const double totalH = std::max(1, maxY - minY);
        const double scale = std::min(area.width() / totalW, area.height() / totalH) * 0.90;

        const double drawnW = totalW * scale;
        const double drawnH = totalH * scale;
        const double offsetX = area.left() + (area.width() - drawnW) * 0.5;
        const double offsetY = area.top() + (area.height() - drawnH) * 0.5;

        for (const auto &o : activeOuts) {
            const double rx = offsetX + (o.logicalRect.x() - minX) * scale;
            const double ry = offsetY + (o.logicalRect.y() - minY) * scale;
            const double rw = std::max(64.0, o.logicalRect.width() * scale);
            const double rh = std::max(46.0, o.logicalRect.height() * scale);
            // Small 3px visual gap so adjacent touching monitors have crisp distinct borders
            QRectF cardRect(rx + 2.0, ry + 2.0, std::max(40.0, rw - 4.0), std::max(36.0, rh - 4.0));
            hitItems_.push_back({o.name, cardRect, true});
        }
    }

    // Place connected-but-inactive outputs as compact pills along bottom strip
    if (!inactiveConnected.empty()) {
        double xCursor = 20.0;
        const double pillY = rect().height() - 34.0;
        for (const auto &o : inactiveConnected) {
            QRectF pill(xCursor, pillY, 132.0, 24.0);
            hitItems_.push_back({o.name, pill, false});
            xCursor += 140.0;
        }
    }
}

void MonitorCanvasWidget::paintEvent(QPaintEvent * /*event*/) {
    rebuildLayoutRects();

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const bool isDark =
        (DGuiApplicationHelper::instance()->themeType() == DGuiApplicationHelper::DarkType);
    const DPalette dpal = DPaletteHelper::instance()->palette(this);
    const QColor accent = palette().color(QPalette::Highlight);
    const QColor textPrimary = palette().color(QPalette::WindowText);
    const QColor textSecondary = dpal.color(DPalette::TextTips);

    // Subtle canvas background grid / surface
    const QColor bgSurface = isDark ? QColor(255, 255, 255, 11) : QColor(0, 0, 0, 9);
    const QColor bgBorder = isDark ? QColor(255, 255, 255, 24) : QColor(0, 0, 0, 18);
    QPainterPath bgPath;
    bgPath.addRoundedRect(QRectF(rect()).adjusted(1.0, 1.0, -1.0, -1.0), 12.0, 12.0);
    p.fillPath(bgPath, bgSurface);
    p.setPen(QPen(bgBorder, 1.0));
    p.drawPath(bgPath);

    if (hitItems_.empty()) {
        p.setPen(textSecondary);
        p.drawText(rect(), Qt::AlignCenter, tr("Nenhum monitor conectado detectado."));
        return;
    }

    for (const auto &item : hitItems_) {
        const OutputState *out = snapshot_.findOutputByName(item.outputName);
        if (!out) continue;

        const bool isSelected = (item.outputName == selectedOutputName_);
        const bool isHovered = (item.outputName == hoveredOutputName_);

        QColor fill;
        QColor border;
        double borderWidth = 1.2;

        if (!item.active) {
            fill = isDark ? QColor(45, 48, 54, 180) : QColor(232, 235, 240, 210);
            border = isSelected ? accent : (isDark ? QColor(255, 255, 255, 45) : QColor(0, 0, 0, 35));
            borderWidth = isSelected ? 2.0 : 1.0;
        } else if (isSelected) {
            fill = accent;
            fill.setAlpha(isDark ? 68 : 38);
            border = accent;
            borderWidth = 2.4;
        } else if (isHovered) {
            fill = isDark ? QColor(62, 68, 78, 235) : QColor(255, 255, 255, 245);
            border = accent.lighter(isDark ? 115 : 125);
            borderWidth = 1.6;
        } else {
            fill = isDark ? QColor(48, 52, 60, 225) : QColor(255, 255, 255, 235);
            border = isDark ? QColor(255, 255, 255, 42) : QColor(0, 0, 0, 32);
            borderWidth = 1.2;
        }

        QPainterPath cardPath;
        const double radius = item.active ? 10.0 : 7.0;
        cardPath.addRoundedRect(item.rect, radius, radius);
        p.fillPath(cardPath, fill);
        p.setPen(QPen(border, borderWidth));
        p.drawPath(cardPath);

        if (dragging_ && item.active && item.outputName != dragSource_ && item.rect.contains(dragPoint_)) {
            const QRectF &r = item.rect;
            p.setPen(QPen(accent, 5.0));
            switch (nearestEdge(r, dragPoint_)) {
            case Qt::LeftEdge: p.drawLine(r.topLeft(), r.bottomLeft()); break;
            case Qt::RightEdge: p.drawLine(r.topRight(), r.bottomRight()); break;
            case Qt::TopEdge: p.drawLine(r.topLeft(), r.topRight()); break;
            case Qt::BottomEdge: p.drawLine(r.bottomLeft(), r.bottomRight()); break;
            }
        }

        if (isSelected && hasFocus()) {
            QPen focusPen(accent, 1.2, Qt::DashLine);
            p.setPen(focusPen);
            p.drawRoundedRect(item.rect.adjusted(-3.0, -3.0, 3.0, 3.0), radius + 2.0, radius + 2.0);
        }

        if (!item.active) {
            QFont f = font();
            f.setPointSizeF(std::max(8.5, f.pointSizeF() - 1.0));
            p.setFont(f);
            p.setPen(textSecondary);
            p.drawText(item.rect.adjusted(8, 0, -8, 0),
                       Qt::AlignVCenter | Qt::AlignLeft,
                       tr("%1 • desativado").arg(out->name));
            continue;
        }

        // Active monitor card typography
        const int observedPct = (out->scaleInfo.kind == ScaleKind::UniformPercent)
                                    ? out->scaleInfo.scalePercent
                                    : qRound(out->scaleInfo.effectivePercentX);
        const int proposedPct = pendingScales_.value(out->name, observedPct);
        const bool hasPending =
            pendingScales_.contains(out->name) &&
            (out->scaleInfo.kind != ScaleKind::UniformPercent || proposedPct != observedPct);

        QString titleLine = out->name + QStringLiteral(" • ");
        if (out->scaleInfo.kind == ScaleKind::CustomMatrix && !hasPending) {
            titleLine += tr("Personalizada");
        } else if (hasPending) {
            titleLine += QStringLiteral("%1% → %2%").arg(observedPct).arg(proposedPct);
        } else {
            titleLine += QStringLiteral("%1%").arg(observedPct);
        }
        if (out->primary) {
            titleLine += QStringLiteral(" ★");
        }

        const QString resLine = QStringLiteral("%1 × %2")
                                    .arg(out->physicalSize.width())
                                    .arg(out->physicalSize.height());
        const QString subLine = out->friendlyName();

        const QRectF inner = item.rect.adjusted(10.0, 8.0, -10.0, -8.0);

        QFont titleFont = font();
        titleFont.setWeight(QFont::DemiBold);
        p.setFont(titleFont);
        p.setPen(isSelected ? (isDark ? Qt::white : accent.darker(135)) : textPrimary);

        const QFontMetrics fmTitle(titleFont);
        p.drawText(QRectF(inner.left(), inner.top(), inner.width(), fmTitle.height() + 2),
                   Qt::AlignLeft | Qt::AlignVCenter,
                   fmTitle.elidedText(titleLine, Qt::ElideRight, static_cast<int>(inner.width())));

        QFont metaFont = font();
        metaFont.setPointSizeF(std::max(8.5, font().pointSizeF() - 1.0));
        p.setFont(metaFont);
        p.setPen(textSecondary);
        const QFontMetrics fmMeta(metaFont);

        if (inner.height() >= fmTitle.height() + fmMeta.height() + 6) {
            p.drawText(QRectF(inner.left(),
                              inner.top() + fmTitle.height() + 3,
                              inner.width(),
                              fmMeta.height() + 2),
                       Qt::AlignLeft | Qt::AlignVCenter,
                       fmMeta.elidedText(resLine, Qt::ElideRight, static_cast<int>(inner.width())));
        }

        if (inner.height() >= fmTitle.height() + fmMeta.height() * 2 + 12) {
            p.drawText(QRectF(inner.left(),
                              inner.bottom() - fmMeta.height() - 1,
                              inner.width(),
                              fmMeta.height() + 2),
                       Qt::AlignLeft | Qt::AlignVCenter,
                       fmMeta.elidedText(subLine, Qt::ElideRight, static_cast<int>(inner.width())));
        }
    }
}

void MonitorCanvasWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        const QPointF pos = event->position();
        for (const auto &item : hitItems_) {
            if (item.rect.contains(pos)) {
                dragSource_ = item.active ? item.outputName : QString();
                keyboardSource_.clear();
                pressPoint_ = pos;
                if (selectedOutputName_ != item.outputName) {
                    selectedOutputName_ = item.outputName;
                    Q_EMIT outputSelected(selectedOutputName_);
                    update();
                }
                setFocus(Qt::MouseFocusReason);
                event->accept();
                return;
            }
        }
    }
    QWidget::mousePressEvent(event);
}

void MonitorCanvasWidget::mouseMoveEvent(QMouseEvent *event) {
    const QPointF pos = event->position();
    if (!dragSource_.isEmpty() && event->buttons().testFlag(Qt::LeftButton) &&
        (pos - pressPoint_).manhattanLength() >= QApplication::startDragDistance()) {
        dragging_ = true;
        dragPoint_ = pos;
        setCursor(Qt::ClosedHandCursor);
        QToolTip::hideText();
        update();
        event->accept();
        return;
    }
    QString hit;
    for (const auto &item : hitItems_) {
        if (item.rect.contains(pos)) {
            hit = item.outputName;
            break;
        }
    }
    if (hit != hoveredOutputName_) {
        hoveredOutputName_ = hit;
        setCursor(hit.isEmpty() ? Qt::ArrowCursor : Qt::PointingHandCursor);
        if (!hit.isEmpty()) {
            if (const OutputState *o = snapshot_.findOutputByName(hit)) {
                const QString tip =
                    o->active
                        ? tr("%1 (%2)\nFísico: %3 × %4 @ %5 Hz (%6 PPI)\nÁrea lógica XRandR: %7 × %8 em +%9+%10")
                              .arg(o->friendlyName(), o->name)
                              .arg(o->physicalSize.width())
                              .arg(o->physicalSize.height())
                              .arg(o->refreshHz, 0, 'f', 2)
                              .arg(o->physicalPpi, 0, 'f', 1)
                              .arg(o->logicalRect.width())
                              .arg(o->logicalRect.height())
                              .arg(o->logicalRect.x())
                              .arg(o->logicalRect.y())
                        : tr("%1 — Conectado, porém desativado pelo sistema").arg(o->name);
                QToolTip::showText(event->globalPosition().toPoint(), tip, this);
            }
        }
        update();
    }
    QWidget::mouseMoveEvent(event);
}

Qt::Edge MonitorCanvasWidget::nearestEdge(const QRectF &rect, const QPointF &pos) {
    const QPointF delta = pos - rect.center();
    if (std::abs(delta.x()) / rect.width() >= std::abs(delta.y()) / rect.height())
        return delta.x() < 0 ? Qt::LeftEdge : Qt::RightEdge;
    return delta.y() < 0 ? Qt::TopEdge : Qt::BottomEdge;
}

void MonitorCanvasWidget::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        const QString source = dragSource_;
        dragSource_.clear();
        const bool drop = dragging_;
        dragging_ = false;
        unsetCursor();
        update();
        if (drop) {
            for (const auto &item : hitItems_) {
                if (item.active && item.outputName != source && item.rect.contains(event->position())) {
                    const QString anchor = item.outputName;
                    Q_EMIT placementRequested(source, anchor, nearestEdge(item.rect, event->position()));
                    break;
                }
            }
        }
    }
    QWidget::mouseReleaseEvent(event);
}

void MonitorCanvasWidget::leaveEvent(QEvent *event) {
    if (!hoveredOutputName_.isEmpty()) {
        hoveredOutputName_.clear();
        unsetCursor();
        update();
    }
    QWidget::leaveEvent(event);
}

void MonitorCanvasWidget::cycleSelection(int delta) {
    if (hitItems_.empty()) return;
    int idx = 0;
    for (size_t i = 0; i < hitItems_.size(); ++i) {
        if (hitItems_[i].outputName == selectedOutputName_) {
            idx = static_cast<int>(i);
            break;
        }
    }
    const int n = static_cast<int>(hitItems_.size());
    const int next = ((idx + delta) % n + n) % n;
    if (hitItems_[next].outputName != selectedOutputName_) {
        selectedOutputName_ = hitItems_[next].outputName;
        Q_EMIT outputSelected(selectedOutputName_);
        update();
    }
}

void MonitorCanvasWidget::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape) {
        keyboardSource_.clear();
        dragSource_.clear();
        dragging_ = false;
        unsetCursor();
        update();
        event->accept();
        return;
    }
    if (event->key() == Qt::Key_Space) {
        keyboardSource_ = selectedOutputName_;
        QToolTip::showText(mapToGlobal(rect().center()),
                           tr("%1 marcada. Selecione a tela de referência com as setas.")
                               .arg(keyboardSource_), this);
        event->accept();
        return;
    }
    if (event->modifiers() == Qt::ShiftModifier && !keyboardSource_.isEmpty() &&
        keyboardSource_ != selectedOutputName_) {
        Qt::Edge edge;
        switch (event->key()) {
        case Qt::Key_Left: edge = Qt::LeftEdge; break;
        case Qt::Key_Right: edge = Qt::RightEdge; break;
        case Qt::Key_Up: edge = Qt::TopEdge; break;
        case Qt::Key_Down: edge = Qt::BottomEdge; break;
        default: QWidget::keyPressEvent(event); return;
        }
        const QString source = keyboardSource_;
        keyboardSource_.clear();
        Q_EMIT placementRequested(source, selectedOutputName_, edge);
        event->accept();
        return;
    }
    switch (event->key()) {
    case Qt::Key_Left:
    case Qt::Key_Up:
        cycleSelection(-1);
        event->accept();
        return;
    case Qt::Key_Right:
    case Qt::Key_Down:
        cycleSelection(+1);
        event->accept();
        return;
    default:
        if (event->key() >= Qt::Key_1 && event->key() <= Qt::Key_9) {
            const size_t i = static_cast<size_t>(event->key() - Qt::Key_1);
            if (i < hitItems_.size()) {
                selectedOutputName_ = hitItems_[i].outputName;
                Q_EMIT outputSelected(selectedOutputName_);
                update();
                event->accept();
                return;
            }
        }
        break;
    }
    QWidget::keyPressEvent(event);
}

} // namespace dscale
