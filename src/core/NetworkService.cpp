#include "NetworkService.h"
#include "algo/Dijkstra.h"
#include "model/Addressing.h"
#include "algo/Prim.h"
#include "algo/Kruskal.h"

NetworkService::NetworkService() : sim_(net_, log_), failures_(net_, log_) {}

int NetworkService::addRouter(const std::string& name, const std::string& ip, double x, double y) {
    return net_.addRouter(name, ip, x, y);
}

int NetworkService::addLink(int a, int b, int cost) {
    return net_.addLink(a, b, cost);
}

int NetworkService::addLink(int a, int b, LinkSettings settings, bool up) {
    const int id = net_.addLink(a, b, settings);
    if (id != NO_ID) net_.graph().setLinkUp(id, up);
    return id;
}

const Network& NetworkService::network() const { return net_; }

MstResult NetworkService::runPrim() const { return primMst(net_.graph()); }
MstResult NetworkService::runKruskal() const { return kruskalMst(net_.graph()); }
MstComparison NetworkService::runMstComparison() const { return compareMst(net_.graph()); }

std::vector<NetworkService::PrefixRoute> NetworkService::prefixRoutes(
    int source, const std::vector<std::string>& gateways, const std::vector<TransitLink>& links) {
    Graph graph(static_cast<int>(gateways.size()));
    if (source < 0 || source >= graph.nodeCount()) return {};

    std::vector<PrefixRoute> routes;
    routes.push_back({addressing::lanPrefix(gateways[source]) + "0/24", "Connected",
                      "LAN1 (" + gateways[source] + ")", 0});
    std::vector<const TransitLink*> direct(graph.nodeCount(), nullptr);
    for (const auto& link : links) {
        if (!link.up || graph.addEdge(link.a, link.b, link.cost) < 0) continue;
        if (link.a != source && link.b != source) continue;
        const auto subnet = addressing::transit(link.id);
        const bool first = link.a == source;
        direct[first ? link.b : link.a] = &link;
        const auto local = first ? subnet.first : subnet.second;
        routes.push_back({subnet.network, "Connected",
                          addressing::interfaceName(link.id) + " (" + local + ")", 0});
    }

    const auto paths = dijkstra(graph, source);
    for (int dest = 0; dest < graph.nodeCount(); ++dest) {
        if (dest == source) continue;
        const auto network = addressing::lanPrefix(gateways[dest]) + "0/24";
        const auto path = buildPath(paths, source, dest);
        if (path.empty()) {
            routes.push_back({network, "Unreachable", "-", INF_COST});
            continue;
        }
        const auto& link = *direct[path[1]];
        const auto subnet = addressing::transit(link.id);
        const bool first = link.a == source;
        const auto local = first ? subnet.first : subnet.second;
        routes.push_back({network, first ? subnet.second : subnet.first,
                          addressing::interfaceName(link.id) + " (" + local + ")", paths.dist[dest]});
    }
    return routes;
}
