#include "PrimMST.hpp"
#include <functional>
#include <queue>
#include <vector>

MSTResult PrimMST::findMST(const Graph& graph) {
    MSTResult result;
    const int V = graph.getV();
    const auto& adj = graph.getAdj();

    std::vector<bool> visited(V, false);
    std::vector<int> key(V, std::numeric_limits<int>::max());
    std::vector<int> parent(V, -1);

    // Starting again from every unvisited vertex covers disconnected graphs too
    for (int start = 0; start < V; ++start) {
        if (visited[start]) continue;

        std::priority_queue<std::pair<int, int>, std::vector<std::pair<int, int>>, std::greater<>> pq; // (key, vertex)
        pq.push({0, start});

        while (!pq.empty()) {
            int u = pq.top().second;
            pq.pop();
            if (visited[u]) continue;
            visited[u] = true;

            if (parent[u] != -1) {
                result.addEdge(parent[u], u, key[u]);
            }
            for (const auto& [v, weight] : adj[u]) {
                if (!visited[v] && weight < key[v]) {
                    key[v] = weight;
                    parent[v] = u;
                    pq.push({weight, v});
                }
            }
        }
    }

    return result;
}
