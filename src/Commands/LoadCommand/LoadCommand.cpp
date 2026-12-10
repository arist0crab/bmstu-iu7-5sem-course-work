#include "LoadCommand.hpp"
#include "Facade.hpp"

LoadMatrixModelCommand::LoadMatrixModelCommand(const std::string &filename)
    : m_filename(filename) {}

LoadListModelCommand::LoadListModelCommand(const std::string &filename)
    : m_filename(filename) {}

void LoadMatrixModelCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}

void LoadListModelCommand::dispatch(const Facade &facade)
{
    facade.execute(*this);
}
