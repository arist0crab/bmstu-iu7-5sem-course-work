#include "SceneCommand.hpp"
#include "Facade.hpp"

#include <utility>

SetDrawerCommand::SetDrawerCommand(std::shared_ptr<QGraphicsScene> scene)
    : m_scene(std::move(scene)) {}

void InitSceneCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}

void DrawSceneCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}

void SetDrawerCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}

void SetWireframeCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}

void MeasureSceneCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}

void MeasureResolutionCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}

void ClearSceneCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}

void SetLightCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}

void RotateCompositionCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}
