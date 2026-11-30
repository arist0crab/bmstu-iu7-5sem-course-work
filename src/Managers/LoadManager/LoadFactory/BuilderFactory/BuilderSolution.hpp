#pragma once

#include <memory>
#include <string>
#include "BaseBuilder.hpp"
#include "ListBuilder.hpp"
#include "MatrixBuilder.hpp"

class BuilderSolution
{
    public:
        static std::shared_ptr<BaseBuilder> create(const std::string &type)
        {
            if (type == "list")
                return std::make_shared<ListBuilder>();
            if (type == "matrix")
                return std::make_shared<MatrixBuilder>();
            return nullptr;
        }
};