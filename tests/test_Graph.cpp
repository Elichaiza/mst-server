#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
#include "Graph.hpp"

TEST_CASE("Graph Initialization") {
    // Test if graph initializes with the correct number of vertices
    Graph g(5); // A graph with 5 vertices

    CHECK(g.getV() == 5);  // Ensure that the number of vertices is correct
    CHECK(g.getAdj().size() == 5); // Ensure adjacency list size matches the number of vertices

    // Check that the adjacency list is empty initially for each vertex
    for (int i = 0; i < g.getV(); ++i) {
        CHECK(g.getAdj()[i].empty() == true);
    }
}

TEST_CASE("Edges are stored in both directions") {
    Graph g(4);
    CHECK(g.addEdge(0, 1, 10));
    CHECK(g.addEdge(0, 2, 5));

    const auto& adj = g.getAdj();
    REQUIRE(adj[0].size() == 2);
    CHECK(adj[0][0] == std::make_pair(1, 10));
    CHECK(adj[0][1] == std::make_pair(2, 5));
    REQUIRE(adj[1].size() == 1);
    CHECK(adj[1][0] == std::make_pair(0, 10));
    CHECK(adj[3].empty());
}

TEST_CASE("Graph with No Edges") {
    Graph g(3); // A graph with 3 vertices but no edges

    // Ensure that the adjacency list is empty for all vertices
    for (int i = 0; i < g.getV(); ++i) {
        CHECK(g.getAdj()[i].empty() == true);
    }
}

TEST_CASE("Invalid edges are rejected") {
    Graph g(3);
    CHECK_FALSE(g.addEdge(-1, 0, 5));
    CHECK_FALSE(g.addEdge(0, 3, 5));
    CHECK_FALSE(g.addEdge(1, 1, 5));
    CHECK_FALSE(g.removeEdge(900000, 1));
    CHECK_FALSE(g.removeEdge(0, 1)); // no such edge
}

TEST_CASE("Removing an edge removes both directions") {
    Graph g(3);
    g.addEdge(0, 1, 5);
    CHECK(g.removeEdge(1, 0));
    CHECK(g.getAdj()[0].empty());
    CHECK(g.getAdj()[1].empty());
}
