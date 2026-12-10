#pragma once

#include <memory>

class BaseCommand;
class AddDefaultCameraCommand;
class RemoveCameraCommand;
class SetActiveCameraCommand;
class MoveCameraCommand;
class RotateCameraCommand;
class SetCameraPoseCommand;
class LoadMatrixModelCommand;
class LoadListModelCommand;
class AddObjectCommand;
class RemoveObjectCommand;
class MoveObjectCommand;
class RotateObjectCommand;
class ScaleObjectCommand;
class SetCenterCommand;
class SurfaceObjectCommand;
class EditPrimitiveCommand;
class GetPrimitiveSettingsCommand;
class InitSceneCommand;
class DrawSceneCommand;
class SetDrawerCommand;
class SetWireframeCommand;
class MeasureSceneCommand;
class MeasureResolutionCommand;
class ClearSceneCommand;
class SetLightCommand;
class RotateCompositionCommand;

class DrawManager;
class LoadManager;
class SceneManager;
class TransformManager;
class CameraManager;


class Facade
{
    public:
        Facade();
        ~Facade() = default;

        void execute(BaseCommand &command) const;
        void execute(std::shared_ptr<BaseCommand> command) const;

        // Type-specific handlers also receive commands dispatched through BaseCommand.
        void execute(AddDefaultCameraCommand &command) const;
        void execute(RemoveCameraCommand &command) const;
        void execute(SetActiveCameraCommand &command) const;
        void execute(MoveCameraCommand &command) const;
        void execute(RotateCameraCommand &command) const;
        void execute(SetCameraPoseCommand &command) const;
        void execute(LoadMatrixModelCommand &command) const;
        void execute(LoadListModelCommand &command) const;
        void execute(AddObjectCommand &command) const;
        void execute(RemoveObjectCommand &command) const;
        void execute(MoveObjectCommand &command) const;
        void execute(RotateObjectCommand &command) const;
        void execute(ScaleObjectCommand &command) const;
        void execute(SetCenterCommand &command) const;
        void execute(SurfaceObjectCommand &command) const;
        void execute(EditPrimitiveCommand &command) const;
        void execute(GetPrimitiveSettingsCommand &command) const;
        void execute(InitSceneCommand &command) const;
        void execute(DrawSceneCommand &command) const;
        void execute(SetDrawerCommand &command) const;
        void execute(SetWireframeCommand &command) const;
        void execute(MeasureSceneCommand &command) const;
        void execute(MeasureResolutionCommand &command) const;
        void execute(ClearSceneCommand &command) const;
        void execute(SetLightCommand &command) const;
        void execute(RotateCompositionCommand &command) const;

    private:
        std::shared_ptr<DrawManager> m_drawManager;
        std::shared_ptr<LoadManager> m_loadManager;
        std::shared_ptr<SceneManager> m_sceneManager;
        std::shared_ptr<TransformManager> m_transformManager;
        std::shared_ptr<CameraManager> m_cameraManager;
};
