// Result of a minimum spanning tree/forest run (shared by Prim, Kruskal and MstCompare).
#pragma once
#include <vector>

struct MstResult {
    std::vector<int> linkIds;       // links chosen for the tree/forest
    int totalCost = 0;
    int componentCount = 0;         // 1 = tree, >1 = forest (graph was disconnected)
    long long operations = 0;       // counted basic operations (comparisons / heap ops)
    double millis = 0.0;            // wall time
};
