#include "Graph.h"
#include <cmath>
#include <stdexcept>

Graph::Graph(int count) {
    if (count < 0) throw std::invalid_argument("Negative router count");
    adj_.resize(count);
}

int Graph::addNode() {
    adj_.emplace_back();
    return nodeCount() - 1;
}

int Graph::nodeCount() const { return static_cast<int>(adj_.size()); }
int Graph::edgeCount() const { return static_cast<int>(links_.size()); }

int Graph::addEdge(int a, int b, double cost) {
    if (a < 0 || b < 0 || a >= nodeCount() || b >= nodeCount() || a == b ||
        !std::isfinite(cost) || cost < 0) return -1;
    const int id = edgeCount();
    links_.push_back({id, a, b, cost, true, std::nullopt});
    adj_[a].push_back({b, id});
    adj_[b].push_back({a, id});
    return id;
}

int Graph::addEdge(int a, int b, LinkSettings settings) {
    if (!settings.valid()) return -1;
    const int id = addEdge(a, b, settings.routingCost());
    if (id >= 0) links_[id].settings = settings;
    return id;
}

const Link& Graph::link(int id) const { return links_.at(id); }
const std::vector<Link>& Graph::links() const { return links_; }
void Graph::setLinkUp(int id, bool up) { links_.at(id).up = up; }
const std::vector<Adj>& Graph::neighbors(int node) const { return adj_.at(node); }

void Graph::clear() {
    adj_.clear();
    links_.clear();
}
