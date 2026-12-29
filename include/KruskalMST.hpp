#pragma once

#include "MSTAlgorithm.hpp"
#include <vector>
#include <string>

class DisjointSet {
private:
    std::vector<int> parent, rank;

public:
    explicit DisjointSet(int n);
    int find(int x);
    void unite(int x, int y);
};

class KruskalMST : public MSTAlgorithm {
public:
    MSTResult findMST(const Graph& graph) override;
    std::string getName() const override { return "Kruskal"; }
};
