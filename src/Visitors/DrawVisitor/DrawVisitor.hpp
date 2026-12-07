#pragma once

#include <memory>
#include "BaseVisitor.hpp"
#include "BaseCameraImplementation.hpp"
#include "BaseDrawer.hpp"


class DrawVisitor : public BaseVisitor
{
    public:
        DrawVisitor() = default;
        virtual ~DrawVisitor() override = default;

        void setCamera(std::shared_ptr<BaseCameraImplementation> camera) { m_camera = camera; }
        virtual void clearFrame() {}
        virtual void presentFrame() const { m_drawer->presentLines(); }

        void setDrawer(std::shared_ptr<BaseDrawer> drawer) { m_drawer = drawer; }

        void setCompositionTransform(const Transform &transform) { m_composition = transform; }

    protected:
        Transform m_composition = Transform::identity();
        std::shared_ptr<BaseCameraImplementation> m_camera;
        std::shared_ptr<BaseDrawer> m_drawer;
};