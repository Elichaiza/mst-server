#pragma once

#include "MSTAlgorithm.hpp"
#include <string>

class PrimMST : public MSTAlgorithm {
public:
    MSTResult findMST(const Graph& graph) override;
    std::string getName() const override { return "Prim"; }
};
