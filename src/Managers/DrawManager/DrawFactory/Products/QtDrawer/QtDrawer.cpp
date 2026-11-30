#include "QtDrawer.hpp"
#include "RasterFrame.hpp"

#include <QGraphicsPixmapItem>
#include <QImage>
#include <QPainter>

QtDrawer::QtDrawer(std::shared_ptr<QGraphicsScene> scene)
    : m_scene(std::move(scene)), m_item(std::make_unique<QGraphicsPixmapItem>())
{
    m_item->setShapeMode(QGraphicsPixmapItem::BoundingRectShape);
    m_scene->addItem(m_item.get());
}

QtDrawer::~QtDrawer() = default;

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
    m_lines.clear();
}

void QtDrawer::present(const RasterFrame &frame)
{
    const QImage image(reinterpret_cast<const uchar *>(frame.pixels().data()),
                       frame.width(), frame.height(), frame.width() * 4,
                       QImage::Format_ARGB32_Premultiplied);
    const auto size = QSize(getWidth(), getHeight());
    publish(image.size() == size ? image.copy()
                                : image.scaled(size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
}

void QtDrawer::presentLines()
{
    QImage frame(getWidth(), getHeight(), QImage::Format_ARGB32_Premultiplied);
    frame.fill(Qt::transparent);
    publish(std::move(frame));
}

void QtDrawer::publish(QImage image)
{
    if (!m_lines.empty())
    {
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing);
        for (const auto &stroke : m_lines)
        {
            painter.setPen(QPen(stroke.color, 1.25, Qt::SolidLine, Qt::RoundCap));
            painter.drawLine(stroke.line);
        }
    }

    m_item->setPixmap(QPixmap::fromImage(std::move(image)));
}

void QtDrawer::setColor(const QColor &newColor) noexcept
{
    m_color = newColor;
}

void QtDrawer::drawLine(double x1, double y1, double x2, double y2)
{
    m_lines.push_back({QLineF(x1, y1, x2, y2), m_color});
}

void QtDrawer::drawLine(const Vertex &v1, const Vertex &v2)
{
    drawLine(v1.X(), v1.Y(), v2.X(), v2.Y());
}
