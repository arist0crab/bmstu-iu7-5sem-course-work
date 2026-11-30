#include "CameraCommand.hpp"
#include "CameraManager.hpp"
#include <numbers>


AddDefaultCameraCommand::AddDefaultCameraCommand() : m_action(&CameraManager::addDefaultCamera) {}

void AddDefaultCameraCommand::execute()
{
    ((*m_cameraManager).*m_action)();
}

RemoveCameraCommand::RemoveCameraCommand(size_t id) : m_action(&CameraManager::removeCamera), m_id(id) {}

void RemoveCameraCommand::execute()
{
	((*m_cameraManager).*m_action)(m_id);
}

SetActiveCameraCommand::SetActiveCameraCommand(size_t id) : m_action(&CameraManager::setActiveCamera), m_id(id) {}

void SetActiveCameraCommand::execute()
{
	((*m_cameraManager).*m_action)(m_id);
}

MoveCameraCommand::MoveCameraCommand(size_t id, double dx, double dy, double dz) : m_id(id), m_dx(dx), m_dy(dy), m_dz(dz) {}

void MoveCameraCommand::execute()
{
	m_cameraManager->getCamera(m_id);
    auto pose = m_cameraManager->pose();
    pose.position += Vertex(m_dx, m_dy, m_dz);
    m_cameraManager->setPose(pose);
}

RotateCameraCommand::RotateCameraCommand(size_t id, double ax, double ay, double az) : m_id(id), m_ax(ax), m_ay(ay), m_az(az) {}

void RotateCameraCommand::execute()
{
	m_cameraManager->getCamera(m_id);
    auto pose = m_cameraManager->pose();
    constexpr double degrees = 180.0 / std::numbers::pi;
    pose.rotation += Vertex(m_ax * degrees, m_ay * degrees, m_az * degrees);
    m_cameraManager->setPose(pose);
}
void SetCameraPoseCommand::execute()
{
    m_cameraManager->setPose(m_pose);
}
