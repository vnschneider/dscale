#pragma once

#include "core/Types.h"
#include <QMap>
#include <QRectF>
#include <QWidget>
#include <vector>

namespace dscale {

class MonitorCanvasWidget : public QWidget {
    Q_OBJECT

public:
    explicit MonitorCanvasWidget(QWidget *parent = nullptr);

    void setSnapshotAndPending(const DisplaySnapshot &snapshot,
                               const QMap<QString, int> &pendingScales,
                               const QString &selectedOutputName);

    QString selectedOutputName() const { return selectedOutputName_; }

    QSize sizeHint() const override { return {580, 210}; }
    QSize minimumSizeHint() const override { return {420, 175}; }

Q_SIGNALS:
    void outputSelected(const QString &outputName);
    void placementRequested(const QString &output, const QString &anchor, Qt::Edge edge);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    struct HitItem {
        QString outputName;
        QRectF rect;
        bool active{true};
    };

    void rebuildLayoutRects();
    void cycleSelection(int delta);

    DisplaySnapshot snapshot_;
    QMap<QString, int> pendingScales_;
    QString selectedOutputName_;
    QString hoveredOutputName_;
    QString dragSource_;
    QString keyboardSource_;
    QPointF pressPoint_;
    QPointF dragPoint_;
    bool dragging_{false};
    static Qt::Edge nearestEdge(const QRectF &rect, const QPointF &pos);
    std::vector<HitItem> hitItems_;
};

} // namespace dscale
