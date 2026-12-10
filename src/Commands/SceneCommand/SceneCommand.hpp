#pragma once

#include "SurfaceMaterial.hpp"
#include <memory>
#include "BaseCommand.hpp"
#include "FrameMeasurements.hpp"

class BaseDrawer;
class SceneManager;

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
        void execute() override;
};

class SetDrawerCommand final : public SceneCommand
{
public:
    explicit SetDrawerCommand(std::shared_ptr<BaseDrawer> drawer);
    void execute() override;

private:
    std::shared_ptr<BaseDrawer> m_drawer;
};

class SetWireframeCommand final : public SceneCommand
{
public:
    explicit SetWireframeCommand(bool enabled) : m_enabled(enabled) {}
    void execute() override;

private:
    bool m_enabled;
};

class MeasureSceneCommand final : public SceneCommand
{
public:
    void execute() override;
    const FrameMeasurements &result() const noexcept { return m_result; }

private:
    FrameMeasurements m_result{};
};

class MeasureResolutionCommand final : public SceneCommand
{
public:
    explicit MeasureResolutionCommand(std::shared_ptr<BaseDrawer> target);
    void execute() override;
    const FrameMeasurements &result() const noexcept { return m_result; }

private:
    std::shared_ptr<BaseDrawer> m_target;
    FrameMeasurements m_result{};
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
