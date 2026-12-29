#pragma once

#include "MSTAlgorithm.hpp"
#include <memory>
#include <string>
#include <stdexcept>

class MSTFactory {
public:
    static std::unique_ptr<MSTAlgorithm> createAlgorithm(const std::string& algorithmName);
    static std::vector<std::string> getAvailableAlgorithms();
};
