// Prim's minimum spanning tree/forest using MinHeap. Ignores links that are down.
#pragma once
#include "algo/MstResult.h"
#include "ds/Graph.h"

MstResult primMst(const Graph& g);
