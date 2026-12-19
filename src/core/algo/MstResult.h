// Result of a minimum spanning tree/forest run (shared by Prim, Kruskal and MstCompare).
#pragma once
#include <vector>

struct MstResult {
    std::vector<int> linkIds;       // links chosen for the tree/forest
    double totalCost = 0;           // meters, or legacy weight for cost-only edges
    int componentCount = 0;         // 1 = tree, >1 = forest (graph was disconnected)
    long long operations = 0;       // edge scans plus heap calls, sort comparisons or union attempts
    double millis = 0.0;            // wall time
};
