// Kruskal's minimum spanning tree/forest using Sorting and DisjointSet. Ignores links that are down.
#pragma once
#include "algo/MstResult.h"
#include "ds/Graph.h"

MstResult kruskalMst(const Graph& g);
