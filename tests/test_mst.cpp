#include <doctest/doctest.h>
#include "NetworkService.h"
#include "algo/Kruskal.h"
#include "algo/Prim.h"
#include "ds/DisjointSet.h"
#include <cmath>
#include <limits>

namespace {
void checkForest(const Graph& graph, const MstResult& result, int parts, double expected) {
    CHECK(result.componentCount == parts);
    CHECK(static_cast<int>(result.linkIds.size()) == graph.nodeCount() - parts);
    CHECK(result.totalCost == doctest::Approx(expected));
    CHECK(std::isfinite(result.millis));
    CHECK(result.millis >= 0);
    if (graph.edgeCount() > 0) CHECK(result.operations > 0);

    DisjointSet forest(graph.nodeCount());
    double sum = 0;
    for (int id : result.linkIds) {
        const auto& edge = graph.link(id);
        CHECK(edge.up);
        CHECK(forest.unite(edge.a, edge.b));
        sum += edge.cablingWeight();
    }
    CHECK(sum == doctest::Approx(expected));
    for (const auto& edge : graph.links())
        if (edge.up) CHECK(forest.connected(edge.a, edge.b));
}

void checkBoth(const Graph& graph, int parts, double length) {
    const auto comparison = compareMst(graph);
    CHECK(comparison.sameTotalCost);
    checkForest(graph, comparison.prim, parts, length);
    checkForest(graph, comparison.kruskal, parts, length);
}
} // namespace

TEST_CASE("Empty and isolated routers form zero-length forests") {
    checkBoth(Graph(0), 0, 0);
    checkBoth(Graph(1), 1, 0);
    checkBoth(Graph(4), 4, 0);
}

TEST_CASE("Cabling uses distance even when the longer link has the lowest routing cost") {
    Graph graph(3);
    graph.addEdge(0, 1, {500, 10000});
    graph.addEdge(0, 2, {25, 10});
    graph.addEdge(1, 2, {30, 1});
    checkBoth(graph, 1, 55);
    graph.setLinkUp(1, false);
    checkBoth(graph, 1, 530);
    graph.setLinkUp(1, true);
    checkBoth(graph, 1, 55);
}

TEST_CASE("Two trees and an isolated router survive a bridge failure") {
    Graph graph(6);
    graph.addEdge(0, 1, 1.25);
    graph.addEdge(1, 2, 0.5);
    graph.addEdge(0, 2, 4);
    graph.addEdge(3, 4, 2);
    graph.addEdge(2, 3, 0);
    graph.setLinkUp(4, false);
    checkBoth(graph, 3, 3.75);
    graph.setLinkUp(4, true);
    checkBoth(graph, 2, 3.75);
    for (int i = 0; i < graph.edgeCount(); ++i) graph.setLinkUp(i, false);
    checkBoth(graph, 6, 0);
}

TEST_CASE("Tied cycles and parallel links yield valid minimum trees") {
    Graph graph(4);
    graph.addEdge(0, 1, 5);
    graph.addEdge(0, 1, 1);
    graph.addEdge(1, 2, 1);
    graph.addEdge(2, 3, 1);
    graph.addEdge(3, 0, 1);
    checkBoth(graph, 1, 3);
}

TEST_CASE("Service compares demo plans and records repeatable work counts") {
    NetworkService service;
    for (int i = 1; i <= 5; ++i)
        REQUIRE(service.addRouter("R" + std::to_string(i),
                                  "192.168." + std::to_string(i) + ".1", 0, 0) == i - 1);
    service.addLink(0, 1, {200, 2500});
    service.addLink(0, 2, {100, 5000});
    service.addLink(1, 2, {50, 10000});
    service.addLink(1, 3, {250, 2000});
    service.addLink(2, 3, {400, 1250});
    service.addLink(3, 4, {150, 1000});
    service.addLink(0, 4, {1, 1}, false);
    const auto comparison = service.runMstComparison();
    CHECK(comparison.sameTotalCost);
    checkForest(service.network().graph(), comparison.prim, 1, 550);
    checkForest(service.network().graph(), comparison.kruskal, 1, 550);
    CHECK(service.runPrim().operations == comparison.prim.operations);
    CHECK(service.runKruskal().operations == comparison.kruskal.operations);
    CHECK_FALSE(service.network().graph().link(6).up);
}

TEST_CASE("Minimum length matches exhaustive enumeration of four-router spanning trees") {
    Graph graph(4);
    graph.addEdge(0, 1, 9);
    graph.addEdge(0, 2, 3);
    graph.addEdge(0, 3, 8);
    graph.addEdge(1, 2, 4);
    graph.addEdge(1, 3, 2);
    graph.addEdge(2, 3, 6);
    for (int failed = -1; failed < graph.edgeCount(); ++failed) {
        if (failed >= 0) graph.setLinkUp(failed, false);
        double minimum = std::numeric_limits<double>::infinity();
        for (int subset = 0; subset < (1 << graph.edgeCount()); ++subset) {
            DisjointSet tree(4);
            double cost = 0;
            int selected = 0;
            for (const auto& edge : graph.links()) {
                if (!edge.up || !(subset & (1 << edge.id))) continue;
                ++selected;
                tree.unite(edge.a, edge.b);
                cost += edge.cost;
            }
            if (selected == 3 && tree.components() == 1 && cost < minimum) minimum = cost;
        }
        checkBoth(graph, 1, minimum);
        if (failed >= 0) graph.setLinkUp(failed, true);
    }
}
