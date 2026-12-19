#include "Dijkstra.h"
#include "ds/MinHeap.h"
#include "model/Types.h"

ShortestPaths dijkstra(const Graph& graph, int source) {
    const int count = graph.nodeCount();
    ShortestPaths paths;
    paths.dist.assign(count, INF_COST);
    paths.prev.assign(count, NO_ID);
    if (source < 0 || source >= count) return paths;

    MinHeap<double> pending(count);
    paths.dist[source] = 0;
    pending.push(source, 0);
    while (!pending.empty()) {
        const int from = pending.pop();
        for (const auto& edge : graph.neighbors(from)) {
            const auto& link = graph.link(edge.linkId);
            if (!link.up) continue;
            const double cost = paths.dist[from] + link.cost;
            if (cost >= paths.dist[edge.to]) continue;
            paths.dist[edge.to] = cost;
            paths.prev[edge.to] = from;
            if (pending.contains(edge.to)) pending.decreaseKey(edge.to, cost);
            else pending.push(edge.to, cost);
        }
    }
    return paths;
}

std::vector<int> buildPath(const ShortestPaths& paths, int source, int target) {
    std::vector<int> reversed;
    while (target >= 0 && target < static_cast<int>(paths.prev.size()) &&
           reversed.size() < paths.prev.size()) {
        reversed.push_back(target);
        if (target == source) return {reversed.rbegin(), reversed.rend()};
        target = paths.prev[target];
    }
    return {};
}
