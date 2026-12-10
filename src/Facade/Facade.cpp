#include "Facade.hpp"
#include "CameraCommand.hpp"
#include "CameraManager.hpp"
#include "DrawManager.hpp"
#include "LoadCommand.hpp"
#include "LoadManager.hpp"
#include "ManagerSolution.hpp"
#include "ObjectCommand.hpp"
#include "QtDrawer.hpp"
#include "QtDrawerFactory.hpp"
#include "SceneCommand.hpp"
#include "SceneManager.hpp"
#include "TransformManager.hpp"

#include <numbers>
#include <stdexcept>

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
    command.dispatch(*this);
}

void Facade::execute(std::shared_ptr<BaseCommand> command) const
{
    if (!command)
        throw std::invalid_argument("Команда не задана.");
    execute(*command);
}

void Facade::execute(AddDefaultCameraCommand &) const
{
    m_cameraManager->addDefaultCamera();
}

void Facade::execute(RemoveCameraCommand &command) const
{
    m_cameraManager->removeCamera(command.m_id);
}

void Facade::execute(SetActiveCameraCommand &command) const
{
    m_cameraManager->setActiveCamera(command.m_id);
}

void Facade::execute(MoveCameraCommand &command) const
{
    m_cameraManager->getCamera(command.m_id);
    auto pose = m_cameraManager->pose();
    pose.position += Vertex(command.m_dx, command.m_dy, command.m_dz);
    m_cameraManager->setPose(pose);
}

void Facade::execute(RotateCameraCommand &command) const
{
    m_cameraManager->getCamera(command.m_id);
    auto pose = m_cameraManager->pose();
    constexpr double degrees = 180.0 / std::numbers::pi;
    pose.rotation += Vertex(command.m_ax * degrees, command.m_ay * degrees, command.m_az * degrees);
    m_cameraManager->setPose(pose);
}

void Facade::execute(SetCameraPoseCommand &command) const
{
    m_cameraManager->setPose(command.m_pose);
}

void Facade::execute(LoadMatrixModelCommand &command) const
{
    m_loadManager->load(command.m_filename, "matrix");
}

void Facade::execute(LoadListModelCommand &command) const
{
    m_loadManager->load(command.m_filename, "list");
}

void Facade::execute(AddObjectCommand &command) const
{
    m_sceneManager->addObject(command.m_object);
}

void Facade::execute(RemoveObjectCommand &command) const
{
    m_sceneManager->removeObject(command.m_id);
}

void Facade::execute(MoveObjectCommand &command) const
{
    m_transformManager->moveObject(command.m_id, command.m_dx, command.m_dy, command.m_dz);
}

void Facade::execute(RotateObjectCommand &command) const
{
    m_transformManager->rotateObject(command.m_id, command.m_ax, command.m_ay, command.m_az);
}

void Facade::execute(ScaleObjectCommand &command) const
{
    m_transformManager->scaleObject(command.m_id, command.m_kx, command.m_ky, command.m_kz);
}

void Facade::execute(SetCenterCommand &command) const
{
    m_sceneManager->setCenter(command.m_id, command.m_center);
}

void Facade::execute(SurfaceObjectCommand &command) const
{
    m_sceneManager->toSurface(command.m_id);
}

void Facade::execute(EditPrimitiveCommand &command) const
{
    if (command.m_id)
        m_sceneManager->updatePrimitive(*command.m_id, command.m_settings);
    else
        m_sceneManager->addPrimitive(command.m_settings);
}

void Facade::execute(GetPrimitiveSettingsCommand &command) const
{
    const auto primitive = std::dynamic_pointer_cast<PrimitiveModel>(
        m_sceneManager->getObject(command.m_id));
    if (!primitive)
    {
        command.m_result.reset();
        return;
    }

    command.m_result = primitive->settings();
    command.m_result->position = primitive->getCenter();
}

void Facade::execute(InitSceneCommand &) const
{
    m_sceneManager->initScene();
}

void Facade::execute(DrawSceneCommand &) const
{
    m_drawManager->drawScene();
}

void Facade::execute(SetDrawerCommand &command) const
{
    m_drawManager->setDrawer(command.m_scene ? QtDrawerFactory(command.m_scene).createDrawer() : nullptr);
}

void Facade::execute(SetWireframeCommand &command) const
{
    m_drawManager->setWireframe(command.m_enabled);
}

void Facade::execute(MeasureSceneCommand &command) const
{
    command.m_result = m_drawManager->measureScene();
}

void Facade::execute(MeasureResolutionCommand &command) const
{
    const auto target = std::make_shared<QtDrawer>(command.m_size.width, command.m_size.height);
    command.m_result = m_drawManager->measureResolution(target);
}

void Facade::execute(ClearSceneCommand &) const
{
    m_sceneManager->clear();
}

void Facade::execute(SetLightCommand &command) const
{
    m_sceneManager->setLight(command.m_light);
}

void Facade::execute(RotateCompositionCommand &command) const
{
    m_sceneManager->rotateComposition(command.m_pitch, command.m_yaw);
}
