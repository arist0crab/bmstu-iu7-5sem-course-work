#include "CameraCommand.hpp"
#include "Facade.hpp"

RemoveCameraCommand::RemoveCameraCommand(size_t id)
    : m_id(id) {}

SetActiveCameraCommand::SetActiveCameraCommand(size_t id)
    : m_id(id) {}

MoveCameraCommand::MoveCameraCommand(size_t id, double dx, double dy, double dz)
    : m_id(id), m_dx(dx), m_dy(dy), m_dz(dz) {}

RotateCameraCommand::RotateCameraCommand(size_t id, double ax, double ay, double az)
    : m_id(id), m_ax(ax), m_ay(ay), m_az(az) {}

void AddDefaultCameraCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}

void RemoveCameraCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}

void SetActiveCameraCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}

void MoveCameraCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}

void RotateCameraCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}

void SetCameraPoseCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}
