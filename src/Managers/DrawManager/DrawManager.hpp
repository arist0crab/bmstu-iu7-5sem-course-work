#pragma once

#include <memory>
#include "BaseManager.hpp"
#include "BaseDrawer.hpp"
#include "DrawCarcassVisitor.hpp"
#include "DrawVisitor.hpp"
#include "FrameMeasurements.hpp"
#include "ManagerSolution.hpp"
#include "CameraManager.hpp"
#include "SceneManager.hpp"

class DrawManager : public BaseManager
{
    public:
        DrawManager() = default;
        virtual ~DrawManager() override = default;

        void setDrawer(std::shared_ptr<BaseDrawer> drawer);
        void draw(std::shared_ptr<DrawVisitor> visitor);
        void drawScene();
        FrameMeasurements measureScene();
        FrameMeasurements measureResolution(const std::shared_ptr<BaseDrawer> &target);
        void setWireframe(bool enabled) noexcept { m_wireframe = enabled; }

    private:
        std::shared_ptr<DrawVisitor> makeVisitor(FrameSize buffer) const;
        bool buildFrame(const std::shared_ptr<DrawVisitor> &visitor,
                        const std::shared_ptr<BaseDrawer> &drawer);
        FrameMeasurements measureFrames(const std::shared_ptr<BaseDrawer> &drawer,
                                        bool reuseBuffers);

        std::shared_ptr<BaseDrawer> m_drawer;
        bool m_wireframe = false;
};
