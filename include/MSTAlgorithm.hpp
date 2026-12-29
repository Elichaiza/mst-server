#pragma once

#include "Graph.hpp"
#include <vector>
#include <memory>
#include <limits>

struct MSTResult {
    std::vector<std::pair<std::pair<int, int>, int>> edges; // ((u,v), weight)
    int totalWeight;
    int longestDistance;
    double averageDistance;
    int shortestDistance;
    
    MSTResult();
    void addEdge(int u, int v, int w);
    void calculateMetrics(const Graph& originalGraph);
};

class MSTAlgorithm {
protected:
    std::vector<std::vector<int>> calculateAllPairsShortest(
        const Graph& g, const std::vector<std::pair<std::pair<int, int>, int>>& mstEdges);

public:
    virtual ~MSTAlgorithm() = default;
    virtual MSTResult findMST(const Graph& graph) = 0;
    virtual std::string getName() const = 0;
};
