#pragma once

#include "DrawVisitor.hpp"
#include "RasterFrame.hpp"

class DrawSurfaceVisitor final : public DrawVisitor
{
public:
    DrawSurfaceVisitor(int width, int height, PointLight light);
    void visit(BaseCameraImplementation &) const override {}
    void visit(BaseStructure &structure) const override;
    void visit(SurfaceStructure &structure) const override;
    void clearFrame() override { m_frame.clear(); }
    void presentFrame() const override { m_drawer->present(m_frame); }
    const RasterFrame &frame() const noexcept { return m_frame; }

private:
    PointLight m_light;
    mutable RasterFrame m_frame;
};
