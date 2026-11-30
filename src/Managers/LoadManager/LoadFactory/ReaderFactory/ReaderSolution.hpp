#pragma once

#include <memory>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>
#include <unordered_map>
#include "BaseReaderCreator.hpp"
#include "TxtReaderCreator.hpp"
#include "ObjReaderCreator.hpp"

class ReaderSolution
{
    public:
        static std::shared_ptr<BaseReaderCreator> getCreator(const std::string &filename)
        {
            static const std::unordered_map<std::string, std::shared_ptr<BaseReaderCreator>> creators = {
                {".txt", std::make_shared<TxtReaderCreator>()},
                {".obj", std::make_shared<ObjReaderCreator>()}
            };
            
            auto ext = std::filesystem::path(std::u8string(filename.begin(), filename.end())).extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            auto it = creators.find(ext);
            
            return (it != creators.end()) ? it->second : nullptr;
        }
};