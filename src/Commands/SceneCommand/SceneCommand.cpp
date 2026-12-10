#include "SceneCommand.hpp"
#include "CameraManager.hpp"
#include "DrawManager.hpp"
#include "SceneManager.hpp"

#include <utility>

InitSceneCommand::InitSceneCommand() : m_action(&SceneManager::initScene) {}

void InitSceneCommand::execute()
{
    ((*m_sceneManager).*m_action)();
}

void DrawSceneCommand::execute()
{
    m_drawManager->drawScene();
}

SetDrawerCommand::SetDrawerCommand(std::shared_ptr<BaseDrawer> drawer)
    : m_drawer(std::move(drawer)) {}

void SetDrawerCommand::execute()
{
    m_drawManager->setDrawer(m_drawer);
}

void SetWireframeCommand::execute()
{
    m_drawManager->setWireframe(m_enabled);
}

void MeasureSceneCommand::execute()
{
    m_result = m_drawManager->measureScene();
}

MeasureResolutionCommand::MeasureResolutionCommand(std::shared_ptr<BaseDrawer> target)
    : m_target(std::move(target)) {}

void MeasureResolutionCommand::execute()
{
    m_result = m_drawManager->measureResolution(m_target);
}

ClearSceneCommand::ClearSceneCommand() : m_action(&SceneManager::clear) {}

void ClearSceneCommand::execute()
{
    ((*m_sceneManager).*m_action)();
}

void SetLightCommand::execute()
{
    m_sceneManager->setLight(m_light);
}

void RotateCompositionCommand::execute()
{
    m_sceneManager->rotateComposition(m_pitch, m_yaw);
}
