#pragma once

#include <memory>
#include <optional>
#include <vector>
#include <QLineF>
#include <QGraphicsScene>
#include <QImage>
#include "BaseDrawer.hpp"



class QGraphicsPixmapItem;
class QPainter;

class QtDrawer : public BaseDrawer
{
    public:
        QtDrawer() = delete;
        QtDrawer(std::shared_ptr<QGraphicsScene> scene);
        QtDrawer(int width, int height);
        ~QtDrawer() override;

        size_t getWidth() const noexcept override;
        size_t getHeight() const noexcept override;

        void clear() override;
        void setCoordinateProjection(const Transform &projection) override;
        void present(const RasterFrame &frame) override;
        void presentLines() override;
        void displayPreparedFrame() override;
        void discardPreparedFrame() override;
        void setColor(const QColor &newColor) noexcept;
        void drawLine(const Vertex &v1, const Vertex &v2) override;
        void drawLine(const double x1, const double y1, const double x2, const double y2) override;

    private:
        struct Stroke
        {
            QLineF line;
            QColor color;
        };

        void paintOverlays(QImage &image) const;
        void paintCoordinateAxes(QPainter &painter, QSize size) const;

        QImage m_preparedFrame;
        std::optional<Transform> m_coordinateProjection;
        std::vector<Stroke> m_lines;
        QColor m_color{189, 147, 249};
        std::shared_ptr<QGraphicsScene> m_scene;
        std::unique_ptr<QGraphicsPixmapItem> m_item;
};