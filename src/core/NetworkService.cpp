#include "io/PacketIO.h"
#include "NetworkService.h"
#include "io/TopologyIO.h"
#include "algo/Dijkstra.h"
#include "model/Addressing.h"
#include "algo/Prim.h"
#include "algo/Kruskal.h"

NetworkService::NetworkService() : sim_(net_, log_) {}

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

int NetworkService::addDevice(const std::string& name, const std::string& ip, DeviceType type,
                              int gateway, double x, double y) {
    return net_.addDevice(name, ip, type, gateway, x, y);
}

bool NetworkService::loadFile(const std::string& path, std::string& error) {
    if (!loadTopology(path, net_, error)) return false;
    sim_.reset();
    return true;
}

bool NetworkService::saveFile(const std::string& path, std::string& error) {
    return saveTopology(path, net_, error);
}

void NetworkService::clear() {
    sim_.reset();
    net_.clear();
}

bool NetworkService::setQueueCapacity(int routerId, int capacity) {
    return net_.router(routerId).setQueueCapacity(capacity);
}

void NetworkService::recomputeRoutes() { net_.recomputeRoutingTables(); }
const RoutingTable& NetworkService::routingTable(int id) const { return net_.router(id).table; }
int NetworkService::sendPacket(int src, int dst) { return sim_.sendPacket(src, dst); }
int NetworkService::sendPackets(const PacketRequest& request) { return sim_.sendPackets(request); }
void NetworkService::step() { sim_.step(); }
void NetworkService::resetSimulation() { sim_.reset(); }
bool NetworkService::simulationIdle() const { return sim_.idle(); }
const SimulationStats& NetworkService::stats() const { return sim_.stats(); }
const std::vector<Packet>& NetworkService::delivered() const { return sim_.delivered(); }
ReachabilityReport NetworkService::failLink(int linkId) { return sim_.setLinkUp(linkId, false); }
ReachabilityReport NetworkService::restoreLink(int linkId) { return sim_.setLinkUp(linkId, true); }
void NetworkService::setLinkUp(int linkId, bool up) { sim_.setLinkUp(linkId, up); }
EventLog& NetworkService::log() { return log_; }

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

bool NetworkService::loadPacketFile(const std::string& path, std::string& error) {
    std::vector<PacketRequest> requests;
    const int available = SimulationStats::maxActive - stats().active();
    if (!loadPackets(path, net_, available, requests, error)) return false;
    // All rows passed the simulator's checks against the cumulative capacity.
    for (const auto& request : requests) sim_.sendPackets(request);
    return true;
}

bool NetworkService::savePacketFile(const std::string& path, std::string& error) const {
    return savePackets(path, net_, sim_.lastBatch(), error);
}
