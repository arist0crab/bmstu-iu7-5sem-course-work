#pragma once

#include <memory>
#include "VisibleObject.hpp"
#include "BaseStructure.hpp"

class BaseModel : public VisibleObject
{
    public:
        BaseModel() = default;
        explicit BaseModel(std::shared_ptr<BaseStructure> structure);
        virtual ~BaseModel() override = default;

        std::shared_ptr<BaseStructure> getStructure() const;
        Vertex getCenter() const noexcept override;
        void setCenter(const Vertex &center) noexcept override;

    protected:
        std::shared_ptr<BaseStructure> m_structure;
};