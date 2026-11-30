#include "CameraManager.hpp"
#include "CameraException.hpp"
#include "DefaultCamera.hpp"
#include "DefaultCameraImplementation.hpp"

#include <numbers>
#include <stdexcept>

void CameraManager::setActiveCamera(size_t id)
{
    getCamera(id);
}

std::shared_ptr<BaseCamera> CameraManager::getCamera(size_t id) const
{
    if (id != 0 || !m_camera)
        throw CameraNotFoundException("Камера не найдена.");
    return m_camera;
}

void CameraManager::removeCamera(size_t id)
{
    getCamera(id);
    throw std::logic_error("Единственную камеру нельзя удалить.");
}

void CameraManager::addDefaultCamera()
{
    if (!m_camera)
        setPose(CameraPose{});
}

void CameraManager::setPose(const CameraPose &pose)
{
    for (double value : {pose.position.X(), pose.position.Y(), pose.position.Z(),
                         pose.rotation.X(), pose.rotation.Y(), pose.rotation.Z()})
        if (!std::isfinite(value) || std::abs(value) > 10000)
            throw std::invalid_argument("Недопустимый параметр камеры.");

    constexpr double radians = std::numbers::pi / 180.0;
    auto transform = Transform::rotate(pose.rotation.X() * radians,
                                       pose.rotation.Y() * radians,
                                       pose.rotation.Z() * radians);
    transform.setTranslation(pose.position.X(), pose.position.Y(), pose.position.Z());
    auto implementation = std::make_shared<DefaultCameraImplementation>(
        Vertex(0, 0, 0), Vertex(0, 0, -1));
    implementation->transform(transform);
    m_camera = std::make_shared<DefaultCamera>(std::move(implementation));
    m_pose = pose;
}
