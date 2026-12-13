// Runs Prim and Kruskal on the same graph and compares cost, edges, operation counts and time.
#pragma once
#include "algo/MstResult.h"
#include "ds/Graph.h"

struct MstComparison {
    MstResult prim;
    MstResult kruskal;
    bool sameTotalCost = false;   // must be true on every graph
};

MstComparison compareMst(const Graph& g);
