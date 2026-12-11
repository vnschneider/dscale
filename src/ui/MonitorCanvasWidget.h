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

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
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
    std::vector<HitItem> hitItems_;
};

} // namespace dscale
