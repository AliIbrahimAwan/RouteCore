#include "MstCompare.h"
#include "Kruskal.h"
#include "Prim.h"
#include <algorithm>
#include <cmath>
#include <limits>

MstComparison compareMst(const Graph& graph) {
    MstComparison result;
    result.prim = primMst(graph);
    result.kruskal = kruskalMst(graph);
    // Legacy fractional weights may be summed in different orders.
    const double a = result.prim.totalCost;
    const double b = result.kruskal.totalCost;
    const double tolerance = std::numeric_limits<double>::epsilon() *
                             graph.nodeCount() * std::max(a, b);
    result.sameTotalCost = std::abs(a - b) <= tolerance;
    return result;
}
