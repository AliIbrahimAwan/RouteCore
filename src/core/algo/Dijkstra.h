// Dijkstra shortest paths using MinHeap; gives dist[] and prev[] for one source router.
#pragma once
#include <vector>
#include "ds/Graph.h"

struct ShortestPaths {
    std::vector<double> dist;   // dist[v] = INF_COST if unreachable
    std::vector<int> prev;   // prev[v] = previous router on the path, NO_ID for source/unreachable
};

// Skips links that are down.
ShortestPaths dijkstra(const Graph& g, int source);

// Router ids from source to target inclusive; empty if target is unreachable.
std::vector<int> buildPath(const ShortestPaths& sp, int source, int target);
