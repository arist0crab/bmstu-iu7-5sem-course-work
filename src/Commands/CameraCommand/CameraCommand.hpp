#pragma once

#include "BaseCommand.hpp"
#include "CameraPose.hpp"
#include <cstddef>

class CameraCommand : public BaseCommand
{
    public:
        CameraCommand() = default;
        virtual ~CameraCommand() override = default;
};

class AddDefaultCameraCommand : public CameraCommand
{
    private:
        void dispatch(const Facade &facade) override;
};

class RemoveCameraCommand : public CameraCommand
{
    public:
        RemoveCameraCommand(size_t id);
        virtual ~RemoveCameraCommand() override = default;

    private:
        friend class Facade;

        void dispatch(const Facade &facade) override;

        size_t m_id;
};

class SetActiveCameraCommand : public CameraCommand
{
    public:
        SetActiveCameraCommand(size_t id);
        virtual ~SetActiveCameraCommand() override = default;

    private:
        friend class Facade;

        void dispatch(const Facade &facade) override;

        size_t m_id;
};

class MoveCameraCommand : public CameraCommand
{
    public:
        MoveCameraCommand(size_t id, double dx, double dy, double dz);
        virtual ~MoveCameraCommand() override = default;

    private:
        friend class Facade;

        void dispatch(const Facade &facade) override;

        size_t m_id;
        double m_dx, m_dy, m_dz;
};

class RotateCameraCommand : public CameraCommand
{
    public:
        RotateCameraCommand(size_t id, double ax, double ay, double az);
        virtual ~RotateCameraCommand() override = default;

    private:
        friend class Facade;

        void dispatch(const Facade &facade) override;

        size_t m_id;
        double m_ax, m_ay, m_az;
};

class SetCameraPoseCommand final : public CameraCommand
{
public:
    explicit SetCameraPoseCommand(CameraPose pose) : m_pose(pose) {}

private:
    friend class Facade;

    void dispatch(const Facade &facade) override;

    CameraPose m_pose;
};
