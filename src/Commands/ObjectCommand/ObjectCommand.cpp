#include "ObjectCommand.hpp"
#include "Facade.hpp"

AddObjectCommand::AddObjectCommand(std::shared_ptr<BaseObject> object)
    : m_object(object) {}

RemoveObjectCommand::RemoveObjectCommand(size_t id)
    : m_id(id) {}

MoveObjectCommand::MoveObjectCommand(size_t id, double dx, double dy, double dz)
    : m_id(id), m_dx(dx), m_dy(dy), m_dz(dz) {}

RotateObjectCommand::RotateObjectCommand(size_t id, double ax, double ay, double az)
    : m_id(id), m_ax(ax), m_ay(ay), m_az(az) {}

ScaleObjectCommand::ScaleObjectCommand(size_t id, double kx, double ky, double kz)
    : m_id(id), m_kx(kx), m_ky(ky), m_kz(kz) {}

SetCenterCommand::SetCenterCommand(size_t id, const Vertex &center)
    : m_id(id), m_center(center) {}

SurfaceObjectCommand::SurfaceObjectCommand(size_t id)
    : m_id(id) {}

void AddObjectCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}

void RemoveObjectCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}

void MoveObjectCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}

void RotateObjectCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}

void ScaleObjectCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}

void SetCenterCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}

void SurfaceObjectCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}

void EditPrimitiveCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}

void GetPrimitiveSettingsCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}
