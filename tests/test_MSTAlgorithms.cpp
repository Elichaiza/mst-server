#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
#include "Graph.hpp"
#include "KruskalMST.hpp"
#include "PrimMST.hpp"

TEST_CASE("KruskalMST: Simple Graph") {
    // Create a graph with 4 vertices
    Graph g(4);

    // Add edges (u, v, weight)
    g.addEdge(0, 1, 10);
    g.addEdge(0, 2, 6);
    g.addEdge(0, 3, 5);
    g.addEdge(1, 3, 15);
    g.addEdge(2, 3, 4);

    KruskalMST kruskal;
    MSTResult mstResult = kruskal.findMST(g);

    // The MST should have V-1 = 3 edges
    CHECK(mstResult.edges.size() == 3);

    // Check the total weight (4 + 5 + 10 = 19)
    CHECK(mstResult.totalWeight == 19);

    // Check if the MST contains the correct edges
    std::vector<std::pair<std::pair<int, int>, int>> expectedEdges = {
        {{2, 3}, 4}, {{0, 3}, 5}, {{0, 1}, 10}
    };

    CHECK(mstResult.edges == expectedEdges);
}

TEST_CASE("KruskalMST: Graph with No Edges") {
    Graph g(3); // Graph with 3 vertices but no edges
    KruskalMST kruskal;
    MSTResult mstResult = kruskal.findMST(g);

    // MST should have no edges and total weight 0
    CHECK(mstResult.edges.size() == 0);
    CHECK(mstResult.totalWeight == 0);
}

TEST_CASE("KruskalMST: Graph with Equal Weights") {
    Graph g(3);
    g.addEdge(0, 1, 1);
    g.addEdge(1, 2, 1);
    g.addEdge(0, 2, 1);

    KruskalMST kruskal;
    MSTResult mstResult = kruskal.findMST(g);

    CHECK(mstResult.edges.size() == 2); // MST for 3 vertices should have 2 edges

    // Total weight should be 2 (1 + 1)
    CHECK(mstResult.totalWeight == 2);
}

TEST_CASE("KruskalMST: Complete Graph") {
    Graph g(4);
    g.addEdge(0, 1, 5);
    g.addEdge(0, 2, 8);
    g.addEdge(0, 3, 7);
    g.addEdge(1, 2, 6);
    g.addEdge(1, 3, 10);
    g.addEdge(2, 3, 3);

    KruskalMST kruskal;
    MSTResult mstResult = kruskal.findMST(g);

    CHECK(mstResult.edges.size() == 3); // MST should have V-1 = 3 edges

    // Total weight should be 14 (3 + 5 + 6)
    CHECK(mstResult.totalWeight == 14);

    // Check if the MST contains the correct edges
    std::vector<std::pair<std::pair<int, int>, int>> expectedEdges = {
        {{2, 3}, 3}, {{0, 1}, 5}, {{1, 2}, 6}
    };

    CHECK(mstResult.edges == expectedEdges);
}

TEST_CASE("PrimMST: Simple Graph") {
    // Create a graph with 4 vertices
    Graph g(4);

    // Add edges (u, v, weight)
    g.addEdge(0, 1, 10);
    g.addEdge(0, 2, 6);
    g.addEdge(0, 3, 5);
    g.addEdge(1, 3, 15);
    g.addEdge(2, 3, 4);

    PrimMST prims;
    MSTResult mstResult = prims.findMST(g);

    // The MST should have V-1 = 3 edges
    CHECK(mstResult.edges.size() == 3);

    // Check the total weight (4 + 5 + 10 = 19), the same as Kruskal
    CHECK(mstResult.totalWeight == 19);
}

TEST_CASE("PrimMST: Graph with No Edges") {
    Graph g(3); // Graph with 3 vertices but no edges
    PrimMST prims;
    MSTResult mstResult = prims.findMST(g);

    // MST should have no edges and total weight 0
    CHECK(mstResult.edges.size() == 0);
    CHECK(mstResult.totalWeight == 0);
}

TEST_CASE("PrimMST: Graph with Equal Weights") {
    Graph g(3);
    g.addEdge(0, 1, 1);
    g.addEdge(1, 2, 1);
    g.addEdge(0, 2, 1);

    PrimMST prims;
    MSTResult mstResult = prims.findMST(g);

    CHECK(mstResult.edges.size() == 2); // MST for 3 vertices should have 2 edges

    // Total weight should be 2 (1 + 1)
    CHECK(mstResult.totalWeight == 2);
}

TEST_CASE("PrimMST: Complete Graph") {
    Graph g(4);
    g.addEdge(0, 1, 5);
    g.addEdge(0, 2, 8);
    g.addEdge(0, 3, 7);
    g.addEdge(1, 2, 6);
    g.addEdge(1, 3, 10);
    g.addEdge(2, 3, 3);

    PrimMST prims;
    MSTResult mstResult = prims.findMST(g);

    CHECK(mstResult.edges.size() == 3); // MST should have V-1 = 3 edges

    // Total weight should be 14 (3 + 5 + 6)
    CHECK(mstResult.totalWeight == 14);
}

TEST_CASE("Both algorithms: the direction an edge was entered in does not matter") {
    Graph g(3);
    CHECK(g.addEdge(1, 0, 5));
    CHECK(g.addEdge(2, 1, 5));

    CHECK(KruskalMST().findMST(g).totalWeight == 10);
    CHECK(PrimMST().findMST(g).totalWeight == 10);
}

TEST_CASE("Both algorithms: a disconnected graph gives a spanning forest") {
    Graph g(4);
    g.addEdge(0, 1, 10);
    g.addEdge(2, 3, 5);

    CHECK(KruskalMST().findMST(g).totalWeight == 15);
    CHECK(PrimMST().findMST(g).totalWeight == 15);
}

TEST_CASE("Metrics: distances along the tree") {
    Graph g(4);
    g.addEdge(0, 1, 1);
    g.addEdge(1, 2, 2);
    g.addEdge(2, 3, 3);
    g.addEdge(0, 3, 9);

    MSTResult result = PrimMST().findMST(g);
    result.calculateMetrics(g);
    CHECK(result.totalWeight == 6);
    CHECK(result.longestDistance == 6);
    CHECK(result.shortestDistance == 1);
    CHECK(result.averageDistance == doctest::Approx(20.0 / 6));
}
