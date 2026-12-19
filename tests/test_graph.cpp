#include <doctest/doctest.h>
#include "ds/Graph.h"
#include <stdexcept>

TEST_CASE("Undirected adjacency shares link ID and failure state") {
    Graph graph(2);
    CHECK(graph.addNode() == 2);
    const int id = graph.addEdge(0, 2, 1.25);
    REQUIRE(id == 0);
    CHECK(graph.edgeCount() == 1);
    CHECK(graph.link(id).cost == 1.25);
    REQUIRE(graph.neighbors(0).size() == 1);
    REQUIRE(graph.neighbors(2).size() == 1);
    CHECK(graph.neighbors(0)[0].to == 2);
    CHECK(graph.neighbors(2)[0].to == 0);
    CHECK(graph.neighbors(2)[0].linkId == id);
    graph.setLinkUp(id, false);
    CHECK_FALSE(graph.link(graph.neighbors(0).at(0).linkId).up);
    graph.setLinkUp(id, true);
    CHECK(graph.link(id).up);
    graph.clear();
    CHECK(graph.nodeCount() == 0);
    CHECK(graph.edgeCount() == 0);
    CHECK(graph.addNode() == 0);
}

TEST_CASE("Invalid edges leave graph unchanged") {
    Graph graph(2);
    CHECK(graph.addEdge(0, 0, 1) == -1);
    CHECK(graph.addEdge(0, 2, 1) == -1);
    CHECK(graph.addEdge(0, 1, -1) == -1);
    CHECK(graph.links().empty());
    CHECK_THROWS_AS(graph.link(0), std::out_of_range);
}
