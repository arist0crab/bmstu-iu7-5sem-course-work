#include "DrawCarcassVisitor.hpp"
#include "RasterFrame.hpp"

void DrawCarcassVisitor::visit(BaseCameraImplementation &) const {}

void DrawCarcassVisitor::visit(BaseStructure &structure) const
{
    if (!m_camera || !m_drawer || !m_drawer->getWidth() || !m_drawer->getHeight())
        return;

    auto vertices = structure.getVertices();
    const double width = m_drawer->getWidth(), height = m_drawer->getHeight();
    const auto projection = m_composition * m_camera->getViewMatrix() *
                            m_camera->getProjectionMatrix(width / height);
    for (auto &vertex : vertices)
        vertex.transform(projection);

    for (const auto &edge : structure.getEdges())
    {
        auto a = vertices.at(edge.getStart()), b = vertices.at(edge.getEnd());
        if (RasterFrame::clipLine(a, b))
            m_drawer->drawLine((1 + a.X() / a.W()) * width / 2, (1 - a.Y() / a.W()) * height / 2,
                               (1 + b.X() / b.W()) * width / 2, (1 - b.Y() / b.W()) * height / 2);
    }
}
