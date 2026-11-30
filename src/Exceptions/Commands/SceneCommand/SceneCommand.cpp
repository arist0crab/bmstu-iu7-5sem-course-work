#include "SceneCommand.hpp"
#include "CameraManager.hpp"
#include "DrawManager.hpp"
#include "SceneManager.hpp"

InitSceneCommand::InitSceneCommand() : m_action(&SceneManager::initScene) {}

void InitSceneCommand::execute()
{
    ((*m_sceneManager).*m_action)();
}

void DrawSceneCommand::execute()
{
    m_drawManager->drawScene(m_interactive);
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
