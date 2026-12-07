#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include "BaseManager.hpp"
#include "BaseDrawer.hpp"
#include "DrawCarcassVisitor.hpp"
#include "DrawVisitor.hpp"
#include "ManagerSolution.hpp"
#include "CameraManager.hpp"
#include "SceneManager.hpp"

struct FrameSize
{
    int width;
    int height;
};

struct CubeProjection
{
    double widthPixels;
    double heightPixels;
    double areaFraction;
};

struct FrameMeasurements
{
    FrameSize buffer;
    FrameSize viewport;
    bool wireframe;
    size_t objectCount;
    size_t faceCount;
    std::optional<CubeProjection> cubeProjection;
    std::array<std::int64_t, 100> nanoseconds;
};

class DrawManager : public BaseManager
{
    public:
        DrawManager() = default;
        virtual ~DrawManager() override = default;

        void setDrawer(std::shared_ptr<BaseDrawer> drawer);
        void draw(std::shared_ptr<DrawVisitor> visitor);
        void drawScene(bool interactive = false);
        FrameMeasurements measureScene(bool interactive = false);
        FrameMeasurements measureResolution(const std::shared_ptr<BaseDrawer> &target);
        void setWireframe(bool enabled) noexcept { m_wireframe = enabled; }

    private:
        FrameSize bufferSize(FrameSize viewport, bool interactive) const;
        std::shared_ptr<DrawVisitor> makeVisitor(FrameSize buffer) const;
        bool buildFrame(const std::shared_ptr<DrawVisitor> &visitor,
                        const std::shared_ptr<BaseDrawer> &drawer);
        FrameMeasurements measureFrames(const std::shared_ptr<BaseDrawer> &drawer,
                                        bool interactive, bool fixedResolution);

        std::shared_ptr<BaseDrawer> m_drawer;
        bool m_wireframe = false;
};