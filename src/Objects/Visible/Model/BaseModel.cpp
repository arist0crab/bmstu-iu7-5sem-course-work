#include "BaseModel.hpp"


BaseModel::BaseModel(std::shared_ptr<BaseStructure> structure) : m_structure(structure) 
{ 
    if (m_structure)
        m_center = m_structure->getCenter();
}

std::shared_ptr<BaseStructure> BaseModel::getStructure() const
{
    return m_structure;
}
Vertex BaseModel::getCenter() const noexcept
{
    return m_structure ? m_structure->getCenter() : BaseObject::getCenter();
}

void BaseModel::setCenter(const Vertex &center) noexcept
{
    if (m_structure)
        m_structure->setCenter(center);
    BaseObject::setCenter(center);
}
