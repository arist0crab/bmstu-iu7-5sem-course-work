#pragma once

#include "SurfaceMaterial.hpp"
#include <memory>
#include "BaseCommand.hpp"

class SceneManager;
class DrawManager;

class SceneCommand : public BaseCommand
{
    public:
        SceneCommand() = default;
        virtual ~SceneCommand() override = default;
};

class InitSceneCommand : public SceneCommand
{
    public:
        InitSceneCommand();
        virtual ~InitSceneCommand() override = default;

        void execute() override;

    private:
        using Action = void (SceneManager::*)();
        Action m_action;
};

class DrawSceneCommand : public SceneCommand
{
    public:
        DrawSceneCommand();
        virtual ~DrawSceneCommand() override = default;

        void execute() override;

    private:
        using Action = void (DrawManager::*)();
        Action m_action;
}; 

class ClearSceneCommand : public SceneCommand
{
    public:
        ClearSceneCommand();
        virtual ~ClearSceneCommand() override = default;

        void execute() override;

    private:
        using Action = void (SceneManager::*)();
        Action m_action;
};
class SetLightCommand final : public SceneCommand
{
public:
    explicit SetLightCommand(PointLight light) : m_light(light) {}
    void execute() override;

private:
    PointLight m_light;
};

class RotateCompositionCommand final : public SceneCommand
{
public:
    RotateCompositionCommand(double pitch, double yaw) : m_pitch(pitch), m_yaw(yaw) {}
    void execute() override;

private:
    double m_pitch;
    double m_yaw;
};
