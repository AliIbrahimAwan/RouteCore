#include "Prim.h"
#include "ds/MinHeap.h"
#include "model/Types.h"
#include <chrono>
#include <limits>

MstResult primMst(const Graph& graph) {
    const auto start = std::chrono::steady_clock::now();
    MstResult result;
    const int count = graph.nodeCount();
    MinHeap<double> frontier(count);
    std::vector<bool> visited(count, false);
    std::vector<double> best(count, std::numeric_limits<double>::infinity());
    std::vector<int> parentLink(count, NO_ID);

    // An empty frontier finishes one component. Restart at each remaining router.
    for (int root = 0; root < count; ++root) {
        if (visited[root]) continue;
        ++result.componentCount;
        frontier.push(root, 0);
        ++result.operations;
        while (!frontier.empty()) {
            const int node = frontier.pop();
            ++result.operations;
            visited[node] = true;
            if (parentLink[node] != NO_ID) {
                result.linkIds.push_back(parentLink[node]);
                result.totalCost += best[node];
            }

            for (const auto& edge : graph.neighbors(node)) {
                ++result.operations;
                const auto& link = graph.link(edge.linkId);
                if (!link.up || visited[edge.to]) continue;
                const double weight = link.cablingWeight();
                if (weight >= best[edge.to]) continue;
                best[edge.to] = weight;
                parentLink[edge.to] = edge.linkId;
                if (frontier.contains(edge.to)) frontier.decreaseKey(edge.to, weight);
                else frontier.push(edge.to, weight);
                ++result.operations;
            }
        }
    }
    result.millis = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - start).count();
    return result;
}
