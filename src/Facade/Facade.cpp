#include "Facade.hpp"
#include <stdexcept>
#include "ManagerSolution.hpp"
#include "DrawManager.hpp"
#include "LoadManager.hpp"
#include "SceneManager.hpp"
#include "TransformManager.hpp"
#include "CameraManager.hpp"


Facade::Facade()
{
    m_drawManager = ManagerSolution::getManager<DrawManager>();
    m_loadManager = ManagerSolution::getManager<LoadManager>();
    m_sceneManager = ManagerSolution::getManager<SceneManager>();
    m_transformManager = ManagerSolution::getManager<TransformManager>();
    m_cameraManager = ManagerSolution::getManager<CameraManager>();
}

void Facade::execute(BaseCommand &command) const
{
    command.setManagers(m_drawManager, m_loadManager, m_sceneManager, m_transformManager, m_cameraManager);
    command.execute();
}

void Facade::execute(std::shared_ptr<BaseCommand> command) const
{
    if (!command)
        throw std::invalid_argument("Команда не задана.");
    execute(*command);
}
