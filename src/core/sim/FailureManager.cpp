#include "FailureManager.h"
#include "ds/DisjointSet.h"

FailureManager::FailureManager(Network& net, EventLog& log) : net_(net), log_(log) {}

ReachabilityReport FailureManager::failLink(int linkId) {
    return setLinkUp(linkId, false, 0, 0);
}

ReachabilityReport FailureManager::restoreLink(int linkId) {
    return setLinkUp(linkId, true, 0, 0);
}

ReachabilityReport FailureManager::setLinkUp(int linkId, bool up, int tick, double timeMs) {
    auto& graph = net_.graph();
    const auto& link = graph.link(linkId); // bounds checked before any mutation
    ReachabilityReport report;
    if (link.up == up) return report;

    // Tables may not have been built yet. Capture the old components from active edges.
    DisjointSet before(net_.routerCount());
    for (const auto& edge : graph.links())
        if (edge.up) before.unite(edge.a, edge.b);

    graph.setLinkUp(linkId, up);
    net_.recomputeRoutingTables();
    report.changed = true;
    for (int a = 0; a < net_.routerCount(); ++a) {
        const auto& table = net_.router(a).table;
        for (int b = a + 1; b < net_.routerCount(); ++b) {
            const bool wasReachable = before.connected(a, b);
            RouteEntry route;
            const bool reachable = table.lookup(b, route);
            if (wasReachable && !reachable) report.lostPairs.emplace_back(a, b);
            if (!wasReachable && reachable) report.regainedPairs.emplace_back(a, b);
        }
    }

    const auto endpoints = net_.router(link.a).name + " - " + net_.router(link.b).name;
    log_.add(tick, up ? EventType::LinkRestored : EventType::LinkFailed,
             endpoints + (up ? " restored" : " failed"), timeMs);
    log_.add(tick, EventType::RoutingRecomputed,
             "Routes updated. Router pairs lost: " + std::to_string(report.lostPairs.size()) +
             ", regained: " + std::to_string(report.regainedPairs.size()), timeMs);
    return report;
}
