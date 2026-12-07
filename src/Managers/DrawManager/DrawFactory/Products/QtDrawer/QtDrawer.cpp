#include "QtDrawer.hpp"
#include "RasterFrame.hpp"

#include <QGraphicsPixmapItem>
#include <QImage>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <stdexcept>
#include <utility>

QtDrawer::QtDrawer(std::shared_ptr<QGraphicsScene> scene)
    : m_scene(std::move(scene)), m_item(std::make_unique<QGraphicsPixmapItem>())
{
    m_item->setShapeMode(QGraphicsPixmapItem::BoundingRectShape);
    m_scene->addItem(m_item.get());
}

QtDrawer::QtDrawer(int width, int height)
    : m_preparedFrame(width, height, QImage::Format_ARGB32_Premultiplied)
{
    if (m_preparedFrame.isNull())
        throw std::runtime_error("Не удалось выделить буфер кадра.");
}

QtDrawer::~QtDrawer() = default;

size_t QtDrawer::getWidth() const noexcept
{
    return static_cast<size_t>(m_scene ? m_scene->width() : m_preparedFrame.width());
}

size_t QtDrawer::getHeight() const noexcept
{
    return static_cast<size_t>(m_scene ? m_scene->height() : m_preparedFrame.height());
}

void QtDrawer::clear()
{
    m_lines.clear();
    m_coordinateProjection.reset();
}

void QtDrawer::setCoordinateProjection(const Transform &projection)
{
    m_coordinateProjection = projection;
}

void QtDrawer::present(const RasterFrame &frame)
{
    const QImage image(reinterpret_cast<const uchar *>(frame.pixels().data()),
                       frame.width(), frame.height(), frame.width() * 4,
                       QImage::Format_ARGB32_Premultiplied);
    const auto size = QSize(getWidth(), getHeight());
    if (!m_scene && image.size() == size)
    {
        std::memcpy(m_preparedFrame.bits(), frame.pixels().data(),
                    frame.pixels().size() * sizeof(std::uint32_t));
    }
    else
    {
        m_preparedFrame = image.size() == size ? image.copy()
            : image.scaled(size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }
    paintOverlays(m_preparedFrame);
}

void QtDrawer::presentLines()
{
    if (m_scene)
        m_preparedFrame = QImage(getWidth(), getHeight(), QImage::Format_ARGB32_Premultiplied);
    m_preparedFrame.fill(Qt::transparent);
    paintOverlays(m_preparedFrame);
}

void QtDrawer::paintOverlays(QImage &image) const
{
    if (!m_lines.empty() || m_coordinateProjection)
    {
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing);
        for (const auto &stroke : m_lines)
        {
            painter.setPen(QPen(stroke.color, 1.25, Qt::SolidLine, Qt::RoundCap));
            painter.drawLine(stroke.line);
        }
        if (m_coordinateProjection)
            paintCoordinateAxes(painter, image.size());
    }
}

void QtDrawer::displayPreparedFrame()
{
    if (m_item)
        m_item->setPixmap(QPixmap::fromImage(std::exchange(m_preparedFrame, QImage{})));
}

void QtDrawer::discardPreparedFrame()
{
    if (m_scene)
        m_preparedFrame = QImage{};
}

void QtDrawer::paintCoordinateAxes(QPainter &painter, QSize size) const
{
    // Clip to an inset rectangle so the arrowheads and their labels fit at the edges.
    const auto bounds = QRectF(QPointF(), QSizeF(size)).adjusted(20, 20, -20, -20);
    if (bounds.isEmpty())
        return;

    const auto projectToClip = [&](Vertex point) {
        point.transform(*m_coordinateProjection);
        point.setX(point.X() * size.width() / bounds.width());
        point.setY(point.Y() * size.height() / bounds.height());
        return point;
    };
    const auto toPixel = [&](const Vertex &point) {
        return QPointF(bounds.center().x() + point.X() / point.W() * bounds.width() * 0.5,
                       bounds.center().y() - point.Y() / point.W() * bounds.height() * 0.5);
    };
    const Vertex origin = projectToClip(Vertex{});
    const double extent = std::max(1.0, std::abs(origin.W()) * 0.34);
    const auto axisSegment = [&](size_t axis, double coordinate) -> std::optional<QLineF> {
        std::array<double, 3> components{};
        components[axis] = coordinate;
        auto start = origin;
        auto end = projectToClip(Vertex(components[0], components[1], components[2]));
        if (!RasterFrame::clipLine(start, end))
            return std::nullopt;
        return QLineF(toPixel(start), toPixel(end));
    };

    const std::array<QColor, 3> colors{QColor("#ff5555"), QColor("#50fa7b"), QColor("#8be9fd")};
    const std::array<QString, 3> names{"X", "Y", "Z"};
    const auto drawAxisLine = [&](const QLineF &line, QColor color, int alpha, Qt::PenStyle style) {
        color.setAlpha(alpha);
        painter.setPen(QPen(color, 1.15, style, Qt::RoundCap));
        painter.drawLine(line);
    };

    for (size_t axis = 0; axis < colors.size(); ++axis)
        if (const auto line = axisSegment(axis, -extent))
            drawAxisLine(*line, colors[axis], 100, Qt::DashLine);

    std::array<std::optional<QPointF>, 3> labelCenters;
    for (size_t axis = 0; axis < colors.size(); ++axis)
    {
        const auto line = axisSegment(axis, extent);
        if (!line)
            continue;
        drawAxisLine(*line, colors[axis], 180, Qt::SolidLine);
        const auto tip = line->p2();
        const double length = line->length();
        if (length < 8)
        {
            // An axis aligned with the line of sight projects to a point.
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(colors[axis], 1.2));
            painter.drawEllipse(tip, 4.5, 4.5);
            labelCenters[axis] = tip + QPointF(13, 9);
            continue;
        }
        const auto direction = (tip - line->p1()) / length;
        const QPointF side(-direction.y(), direction.x());
        const auto base = tip - direction * 7.0;
        painter.setPen(Qt::NoPen);
        painter.setBrush(colors[axis]);
        QPolygonF arrow;
        arrow << tip << base + side * 3.2 << base - side * 3.2;
        painter.drawPolygon(arrow);
        labelCenters[axis] = tip + direction * 11.0;
    }

    auto originStart = origin;
    auto originEnd = origin;
    if (RasterFrame::clipLine(originStart, originEnd))
    {
        painter.setPen(QPen(QColor("#282a36"), 1.2));
        painter.setBrush(QColor("#f8f8f2"));
        painter.drawEllipse(toPixel(origin), 2.8, 2.8);
    }

    auto font = painter.font();
    font.setPixelSize(13);
    font.setBold(true);
    for (size_t axis = 0; axis < colors.size(); ++axis)
    {
        if (!labelCenters[axis])
            continue;
        QPainterPath label;
        label.addText(QPointF(), font, names[axis]);
        label.translate(*labelCenters[axis] - label.boundingRect().center());
        painter.strokePath(label, QPen(QColor("#282a36"), 2.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.fillPath(label, colors[axis]);
    }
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
