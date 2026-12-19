#include "RoutingTable.h"
#include <cmath>
#include <stdexcept>

void RoutingTable::clear() {
    entries_.clear();
    indexByDestination_.clear();
}

void RoutingTable::set(int destination, int nextHop, double cost) {
    if (destination < 0 || nextHop < 0 || !std::isfinite(cost) || cost < 0 || cost >= INF_COST)
        throw std::invalid_argument("Invalid route");
    const auto id = static_cast<std::size_t>(destination);
    if (id >= indexByDestination_.size()) indexByDestination_.resize(id + 1, NO_ID);
    int& index = indexByDestination_[id];
    if (index == NO_ID) {
        entries_.push_back({destination, nextHop, cost});
        index = static_cast<int>(entries_.size()) - 1;
    } else {
        entries_[index] = {destination, nextHop, cost};
    }
}

bool RoutingTable::lookup(int destination, RouteEntry& out) const {
    if (destination < 0 || static_cast<std::size_t>(destination) >= indexByDestination_.size())
        return false;
    const int index = indexByDestination_[destination];
    if (index == NO_ID) return false;
    out = entries_[index];
    return true;
}

const std::vector<RouteEntry>& RoutingTable::entries() const { return entries_; }
