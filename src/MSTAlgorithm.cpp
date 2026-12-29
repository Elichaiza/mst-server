#include "MSTAlgorithm.hpp"
#include <queue>
#include <algorithm>

MSTResult::MSTResult()
    : totalWeight(0)
    , longestDistance(0)
    , averageDistance(0.0)
    , shortestDistance(std::numeric_limits<int>::max())
{}

void MSTResult::addEdge(int u, int v, int w) {
    edges.push_back({{u, v}, w});
    totalWeight += w;
}

void MSTResult::calculateMetrics(const Graph& originalGraph) {
    int V = originalGraph.getV();
    std::vector<std::vector<int>> distances(V, std::vector<int>(V, std::numeric_limits<int>::max()));

    // Initialize with direct edges from MST
    for (const auto& edge : edges) {
        int u = edge.first.first;
        int v = edge.first.second;
        int w = edge.second;
        distances[u][v] = w;
        distances[v][u] = w;
    }

    // Floyd-Warshall algorithm
    for (int k = 0; k < V; k++) {
        for (int i = 0; i < V; i++) {
            for (int j = 0; j < V; j++) {
                if (distances[i][k] != std::numeric_limits<int>::max() &&
                    distances[k][j] != std::numeric_limits<int>::max() &&
                    distances[i][k] + distances[k][j] < distances[i][j]) {
                    distances[i][j] = distances[i][k] + distances[k][j];
                }
            }
        }
    }

    // Calculate metrics
    longestDistance = 0;
    double sum = 0;
    int count = 0;
    shortestDistance = std::numeric_limits<int>::max();

    for (int i = 0; i < V; i++) {
        for (int j = i + 1; j < V; j++) {
            if (distances[i][j] != std::numeric_limits<int>::max()) {
                longestDistance = std::max(longestDistance, distances[i][j]);
                shortestDistance = std::min(shortestDistance, distances[i][j]);
                sum += distances[i][j];
                count++;
            }
        }
    }

    averageDistance = count > 0 ? sum / count : 0;
    if (count == 0) shortestDistance = 0;
}

std::vector<std::vector<int>> MSTAlgorithm::calculateAllPairsShortest(
    const Graph& g, const std::vector<std::pair<std::pair<int, int>, int>>& mstEdges) {

    int V = g.getV();
    std::vector<std::vector<int>> dist(V, std::vector<int>(V, std::numeric_limits<int>::max()));

    // Initialize distances using MST edges
    for (const auto& edge : mstEdges) {
        int u = edge.first.first;
        int v = edge.first.second;
        int w = edge.second;
        dist[u][v] = w;
        dist[v][u] = w;
    }

    // Floyd-Warshall algorithm
    for (int k = 0; k < V; k++) {
        for (int i = 0; i < V; i++) {
            for (int j = 0; j < V; j++) {
                if (dist[i][k] != std::numeric_limits<int>::max() &&
                    dist[k][j] != std::numeric_limits<int>::max() &&
                    dist[i][k] + dist[k][j] < dist[i][j]) {
                    dist[i][j] = dist[i][k] + dist[k][j];
                }
            }
        }
    }

    return dist;
}
