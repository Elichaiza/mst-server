#include "KruskalMST.hpp"
#include <algorithm>

DisjointSet::DisjointSet(int n) : parent(n), rank(n, 0) {
    for (int i = 0; i < n; i++) {
        parent[i] = i;
    }
}

int DisjointSet::find(int x) {
    if (parent[x] != x) {
        parent[x] = find(parent[x]); // Path compression
    }
    return parent[x];
}

void DisjointSet::unite(int x, int y) {
    int px = find(x), py = find(y);
    if (px == py) return;

    if (rank[px] < rank[py]) {
        parent[px] = py;
    } else if (rank[px] > rank[py]) {
        parent[py] = px;
    } else {
        parent[py] = px;
        rank[px]++;
    }
}

MSTResult KruskalMST::findMST(const Graph& graph) {
    MSTResult result;
    int V = graph.getV();
    DisjointSet ds(V);

    std::vector<std::pair<int, std::pair<int, int>>> edges; // (weight, (u, v))
    const auto& adj = graph.getAdj();

    for (int u = 0; u < V; u++) {
        for (const auto& [v, weight] : adj[u]) {
            if (u < v) { // each edge is stored twice; take it once
                edges.push_back({weight, {u, v}});
            }
        }
    }

    std::sort(edges.begin(), edges.end());

    // Take the lightest edges that do not close a cycle
    for (const auto& edge : edges) {
        int weight = edge.first;
        int u = edge.second.first;
        int v = edge.second.second;

        if (ds.find(u) != ds.find(v)) {
            ds.unite(u, v);
            result.addEdge(u, v, weight);
        }
    }

    return result;
}
