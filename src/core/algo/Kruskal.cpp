#include "Kruskal.h"
#include "Sorting.h"
#include "ds/DisjointSet.h"
#include <chrono>

MstResult kruskalMst(const Graph& graph) {
    const auto start = std::chrono::steady_clock::now();
    MstResult result;
    DisjointSet sets(graph.nodeCount());
    std::vector<int> active;
    active.reserve(graph.edgeCount());
    for (const auto& link : graph.links()) {
        ++result.operations;
        if (link.up) active.push_back(link.id);
    }

    mergeSort(active, [&](int a, int b) {
        ++result.operations;
        return graph.link(a).cablingWeight() < graph.link(b).cablingWeight();
    });

    for (int id : active) {
        if (sets.components() == 1) break;
        const auto& link = graph.link(id);
        ++result.operations;
        if (!sets.unite(link.a, link.b)) continue;
        result.linkIds.push_back(id);
        result.totalCost += link.cablingWeight();
    }
    result.componentCount = sets.components();
    result.millis = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - start).count();
    return result;
}
