#pragma once

#include <vector>
#include <iostream>

class Graph {
private:
    int V; // Number of vertices
    std::vector<std::vector<std::pair<int, int>>> adj; // Adjacency list

    bool isValid(int u) const;

public:
    Graph(int v);
    bool addEdge(int u, int v, int w);
    int getV() const;
    const std::vector<std::vector<std::pair<int, int>>>& getAdj() const;
    void print(std::ostream& os) const;
    bool removeEdge(int u, int v);
};
