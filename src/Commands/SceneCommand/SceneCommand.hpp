#pragma once

#include "SurfaceMaterial.hpp"
#include <memory>
#include "BaseCommand.hpp"
#include "FrameMeasurements.hpp"

class QGraphicsScene;

class SceneCommand : public BaseCommand
{
    public:
        SceneCommand() = default;
        virtual ~SceneCommand() override = default;
};

class InitSceneCommand : public SceneCommand
{
    private:
        void dispatch(const Facade &facade) override;
};

class DrawSceneCommand : public SceneCommand
{
    private:
        void dispatch(const Facade &facade) override;
};

class SetDrawerCommand final : public SceneCommand
{
public:
    explicit SetDrawerCommand(std::shared_ptr<QGraphicsScene> scene);

private:
    friend class Facade;

    void dispatch(const Facade &facade) override;

    std::shared_ptr<QGraphicsScene> m_scene;
};

class SetWireframeCommand final : public SceneCommand
{
public:
    explicit SetWireframeCommand(bool enabled) : m_enabled(enabled) {}

private:
    friend class Facade;

    void dispatch(const Facade &facade) override;

    bool m_enabled;
};

class MeasureSceneCommand final : public SceneCommand
{
public:
    const FrameMeasurements &result() const noexcept { return m_result; }

private:
    friend class Facade;

    void dispatch(const Facade &facade) override;

    FrameMeasurements m_result{};
};

class MeasureResolutionCommand final : public SceneCommand
{
public:
    explicit MeasureResolutionCommand(FrameSize size) : m_size(size) {}
    const FrameMeasurements &result() const noexcept { return m_result; }

private:
    friend class Facade;

    void dispatch(const Facade &facade) override;

    FrameSize m_size;
    FrameMeasurements m_result{};
};

class ClearSceneCommand : public SceneCommand
{
    private:
        void dispatch(const Facade &facade) override;
};

class SetLightCommand final : public SceneCommand
{
public:
    explicit SetLightCommand(PointLight light) : m_light(light) {}

private:
    friend class Facade;

    void dispatch(const Facade &facade) override;

    PointLight m_light;
};

class RotateCompositionCommand final : public SceneCommand
{
public:
    RotateCompositionCommand(double pitch, double yaw) : m_pitch(pitch), m_yaw(yaw) {}

private:
    friend class Facade;

    void dispatch(const Facade &facade) override;

    double m_pitch;
    double m_yaw;
};
