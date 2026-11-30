#pragma once

#include <memory>
#include <vector>
#include <QLineF>
#include <QGraphicsScene>
#include "BaseDrawer.hpp"



class QGraphicsPixmapItem;
class QImage;

class QtDrawer : public BaseDrawer
{
    public:
        QtDrawer() = delete;
        QtDrawer(std::shared_ptr<QGraphicsScene> scene);
        ~QtDrawer() override;

        size_t getWidth() const noexcept override;
        size_t getHeight() const noexcept override;

        void clear() override;
        void present(const RasterFrame &frame) override;
        void presentLines() override;
        void setColor(const QColor &newColor) noexcept;
        void drawLine(const Vertex &v1, const Vertex &v2) override;
        void drawLine(const double x1, const double y1, const double x2, const double y2) override;

    private:
        struct Stroke
        {
            QLineF line;
            QColor color;
        };

        void publish(QImage image);
        std::vector<Stroke> m_lines;
        QColor m_color{131, 223, 213};
        std::shared_ptr<QGraphicsScene> m_scene;
        std::unique_ptr<QGraphicsPixmapItem> m_item;
};