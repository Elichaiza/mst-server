#include "Graph.hpp"
#include <algorithm>

Graph::Graph(int v) : V(v), adj(v) {}

bool Graph::isValid(int u) const {
    return u >= 0 && u < V;
}

// The graph is undirected, so each edge is stored in both directions.
// Returns false, and changes nothing, if the edge is not between two different vertices.
bool Graph::addEdge(int u, int v, int w) {
    if (!isValid(u) || !isValid(v) || u == v) return false;
    adj[u].emplace_back(v, w);
    adj[v].emplace_back(u, w);
    return true;
}

int Graph::getV() const {
    return V;
}

const std::vector<std::vector<std::pair<int, int>>>& Graph::getAdj() const {
    return adj;
}

void Graph::print(std::ostream& os) const {
    // Print graph details to the provided ostream
    os << "Graph with " << V << " vertices:\n";
    for (int u = 0; u < V; ++u) {
        os << u << ": ";
        for (const auto& edge : adj[u]) {
            os << edge.first << "(" << edge.second << ") ";
        }
        os << "\n";
    }
}

bool Graph::removeEdge(int u, int v) {
    if (!isValid(u) || !isValid(v)) return false;
    auto eraseFrom = [this](int from, int to) {
        auto& edges = adj[from];
        auto it = std::remove_if(edges.begin(), edges.end(),
                                 [to](const std::pair<int, int>& edge) { return edge.first == to; });
        bool found = it != edges.end();
        edges.erase(it, edges.end());
        return found;
    };
    bool found = eraseFrom(u, v);
    eraseFrom(v, u);
    return found;
}
