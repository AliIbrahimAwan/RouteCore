// Routing table of one router: for each destination router -> next hop + total cost.
#pragma once
#include <vector>
#include "model/Types.h"

struct RouteEntry {
    int destRouter = NO_ID;
    int nextHop = NO_ID;           // router id to forward to (== destRouter if adjacent, self if dest is self)
    double totalCost = INF_COST;
};

class RoutingTable {
public:
    void clear();
    void set(int destRouter, int nextHop, double totalCost);
    bool lookup(int destRouter, RouteEntry& out) const;   // false if no route
    const std::vector<RouteEntry>& entries() const;

private:
    std::vector<RouteEntry> entries_;
    std::vector<int> indexByDestination_;
};
