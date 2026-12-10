#pragma once

#include <string>
#include "BaseCommand.hpp"

class LoadCommand : public BaseCommand
{
    public:
        LoadCommand() = default;
        virtual ~LoadCommand() override = default;
};

class LoadMatrixModelCommand : public LoadCommand
{
    public:
        LoadMatrixModelCommand(const std::string &filename);
        virtual ~LoadMatrixModelCommand() override = default;

    private:
        friend class Facade;

        void dispatch(const Facade &facade) override;

        std::string m_filename;
};

class LoadListModelCommand : public LoadCommand
{
    public:
        LoadListModelCommand(const std::string &filename);
        virtual ~LoadListModelCommand() override = default;

    private:
        friend class Facade;

        void dispatch(const Facade &facade) override;

        std::string m_filename;
};
