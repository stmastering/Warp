#pragma once

#include <QImage>
#include <QPointF>
#include <QRectF>
#include <QWidget>

class ImageCanvas final : public QWidget {
    Q_OBJECT
public:
    explicit ImageCanvas(QWidget* parent = nullptr);

    void setImage(const QImage& image);
    void setActiveAnchor(const QPointF& anchor);
    QPointF imagePointAt(const QPoint& widgetPoint) const;
    QRectF imageTargetRect() const;

signals:
    void anchorPlaced(const QPointF& imagePoint);
    void brushStroke(const QPointF& start, const QPointF& end);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    QImage m_image;
    QPointF m_anchor{-1.0, -1.0};
    qreal m_scale{1.0};
    QPointF m_dragStart{-1.0, -1.0};
};
