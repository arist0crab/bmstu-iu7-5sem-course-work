#include "QtDrawer.hpp"
#include "RasterFrame.hpp"

#include <QGraphicsPixmapItem>
#include <QImage>

QtDrawer::QtDrawer(std::shared_ptr<QGraphicsScene> scene) : m_scene(std::move(scene)) {}

size_t QtDrawer::getWidth() const noexcept
{
    return static_cast<size_t>(m_scene->width());
}

size_t QtDrawer::getHeight() const noexcept
{
    return static_cast<size_t>(m_scene->height());
}

void QtDrawer::clear()
{
    m_scene->clear();
}

void QtDrawer::present(const RasterFrame &frame)
{
    const QImage image(reinterpret_cast<const uchar *>(frame.pixels().data()),
                       frame.width(), frame.height(), frame.width() * 4, QImage::Format_ARGB32);
    m_scene->addPixmap(QPixmap::fromImage(image.copy()))->setZValue(-1);
}

void QtDrawer::setColor(const QColor &newColor) noexcept
{
    m_color = newColor;
}

void QtDrawer::drawLine(double x1, double y1, double x2, double y2)
{
    m_scene->addLine(x1, y1, x2, y2, QPen(m_color, 1.2));
}

void QtDrawer::drawLine(const Vertex &v1, const Vertex &v2)
{
    drawLine(v1.X(), v1.Y(), v2.X(), v2.Y());
}
