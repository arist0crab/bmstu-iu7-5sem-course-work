#pragma once

#include "BaseCamera.hpp"
#include "BaseManager.hpp"

struct CameraPose
{
    Vertex position{5, 4, 10};
    Vertex rotation{-19, 26, 0}; // degrees
};

class CameraManager : public BaseManager
{
public:
    void setActiveCamera(size_t id);
    size_t getActiveCameraId() const noexcept { return 0; }
    std::shared_ptr<BaseCamera> getCamera(size_t id) const;
    std::shared_ptr<BaseCamera> getActiveCamera() const noexcept { return m_camera; }

    void addDefaultCamera();
    void removeCamera(size_t id);
    void setPose(const CameraPose &pose);
    const CameraPose &pose() const noexcept { return m_pose; }

private:
    CameraPose m_pose;
    std::shared_ptr<BaseCamera> m_camera;
};
