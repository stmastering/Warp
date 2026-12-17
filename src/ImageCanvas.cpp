#include "ImageCanvas.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>

ImageCanvas::ImageCanvas(QWidget* parent) : QWidget(parent)
{
    setMinimumSize(520, 420);
    setMouseTracking(true);
    setAutoFillBackground(false);
}

void ImageCanvas::setImage(const QImage& image)
{
    m_image = image;
    m_anchor = {-1.0, -1.0};
    update();
}

void ImageCanvas::setActiveAnchor(const QPointF& anchor)
{
    m_anchor = anchor;
    update();
}

QRectF ImageCanvas::imageTargetRect() const
{
    if (m_image.isNull())
        return {};
    const QSizeF fitted = m_image.size().scaled(size(), Qt::KeepAspectRatio);
    const QPointF topLeft((width() - fitted.width()) / 2.0,
                          (height() - fitted.height()) / 2.0);
    return {topLeft, fitted};
}

QPointF ImageCanvas::imagePointAt(const QPoint& point) const
{
    const QRectF target = imageTargetRect();
    if (m_image.isNull() || !target.contains(point))
        return {-1.0, -1.0};
    const qreal x = (point.x() - target.left()) * m_image.width() / target.width();
    const qreal y = (point.y() - target.top()) * m_image.height() / target.height();
    return {x, y};
}

void ImageCanvas::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.fillRect(rect(), QColor("#101216"));

    // Subtle checker/grid background.
    painter.setPen(QPen(QColor("#1a1e25"), 1));
    constexpr int grid = 28;
    for (int x = 0; x < width(); x += grid)
        painter.drawLine(x, 0, x, height());
    for (int y = 0; y < height(); y += grid)
        painter.drawLine(0, y, width(), y);

    if (m_image.isNull()) {
        painter.setPen(QColor("#87909e"));
        painter.drawText(rect(), Qt::AlignCenter,
                         "AUTOPORTRAIT WARP\n\nDrop an image here or choose Open Image");
        return;
    }

    const QRectF target = imageTargetRect();
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter.drawImage(target, m_image);

    if (m_anchor.x() >= 0.0 && m_anchor.y() >= 0.0) {
        const QPointF p(target.left() + m_anchor.x() * target.width() / m_image.width(),
                        target.top() + m_anchor.y() * target.height() / m_image.height());
        painter.setPen(QPen(QColor("#55d6be"), 1.5));
        painter.setBrush(QColor(85, 214, 190, 45));
        painter.drawEllipse(p, 13, 13);
        painter.setPen(QPen(QColor("#55d6be"), 2));
        painter.drawLine(p + QPointF(-19, 0), p + QPointF(19, 0));
        painter.drawLine(p + QPointF(0, -19), p + QPointF(0, 19));
    }
}

void ImageCanvas::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && !m_image.isNull()) {
        const QPointF point = imagePointAt(event->position().toPoint());
        if (point.x() >= 0.0) {
            m_anchor = point;
            m_dragStart = point;
            emit anchorPlaced(point);
            update();
        }
    }
    QWidget::mousePressEvent(event);
}

void ImageCanvas::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && m_dragStart.x() >= 0.0) {
        const QPointF end = imagePointAt(event->position().toPoint());
        if (end.x() >= 0.0 && QLineF(m_dragStart, end).length() > 2.0)
            emit brushStroke(m_dragStart, end);
        m_dragStart = {-1.0, -1.0};
    }
    QWidget::mouseReleaseEvent(event);
}

void ImageCanvas::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    update();
}
