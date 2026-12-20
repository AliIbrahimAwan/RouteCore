#include "Network.h"
#include "algo/Dijkstra.h"
#include "model/Addressing.h"
#include <cmath>
#include <utility>

void Network::clear() {
    routers_.clear();
    devices_.clear();
    graph_.clear();
    ipIndex_.clear();
    nameIndex_.clear();
}

int Network::routerCount() const { return static_cast<int>(routers_.size()); }
int Network::deviceCount() const { return static_cast<int>(devices_.size()); }
Router& Network::router(int id) { return routers_.at(id); }
const Router& Network::router(int id) const { return routers_.at(id); }
const Device& Network::device(int id) const { return devices_.at(id); }
const std::vector<Router>& Network::routers() const { return routers_; }
const std::vector<Device>& Network::devices() const { return devices_; }
Graph& Network::graph() { return graph_; }
const Graph& Network::graph() const { return graph_; }

bool Network::validRouter(int id) const { return id >= 0 && id < routerCount(); }

bool Network::findByIp(const std::string& ip, NodeRef& out) const {
    return ipIndex_.get(ip, out);
}

int Network::deviceByName(const std::string& name) const {
    NodeRef ref;
    if (!nameIndex_.get(name, ref) || ref.kind != NodeKind::Device) return NO_ID;
    return ref.id;
}

int Network::routerByName(const std::string& name) const {
    NodeRef ref;
    if (!nameIndex_.get(name, ref) || ref.kind != NodeKind::Router) return NO_ID;
    return ref.id;
}

int Network::addRouter(const std::string& name) {
    for (int n = 1; n <= 256; ++n) {
        const auto ip = "192.168." + std::to_string(n % 256) + ".1";
        if (!ipIndex_.contains(ip)) return addRouter(name, ip);
    }
    return NO_ID;
}

int Network::addRouter(const std::string& name, const std::string& ip, double x, double y) {
    if (name.empty() || nameIndex_.contains(name) || !addressing::validGateway(ip) ||
        ipIndex_.contains(ip) || !std::isfinite(x) || !std::isfinite(y)) return NO_ID;

    Router node;
    node.id = routerCount();
    node.name = name;
    node.ip = ip;
    node.x = x;
    node.y = y;
    routers_.push_back(std::move(node));
    const int id = graph_.addNode();
    const NodeRef ref{NodeKind::Router, id};
    nameIndex_.put(routers_.back().name, ref);
    ipIndex_.put(routers_.back().ip, ref);
    return id;
}

std::string Network::freeDeviceIp(int gateway) const {
    if (!validRouter(gateway)) return {};
    const auto prefix = addressing::lanPrefix(router(gateway).ip);
    for (int host = 10; host <= 254; ++host) {
        const auto ip = prefix + std::to_string(host);
        if (!ipIndex_.contains(ip)) return ip;
    }
    return {};
}

int Network::addDevice(const std::string& name, DeviceType type, int gateway) {
    return addDevice(name, freeDeviceIp(gateway), type, gateway);
}

int Network::addDevice(const std::string& name, const std::string& ip, DeviceType type,
                       int gateway, double x, double y) {
    if (!validRouter(gateway) || !addressing::validDevice(ip, router(gateway).ip) ||
        name.empty() || nameIndex_.contains(name) || ipIndex_.contains(ip) ||
        !std::isfinite(x) || !std::isfinite(y)) return NO_ID;
    if (type != DeviceType::PC && type != DeviceType::MOBILE && type != DeviceType::SERVER)
        return NO_ID;

    const int id = deviceCount();
    devices_.push_back({id, name, ip, type, gateway, x, y});
    const NodeRef ref{NodeKind::Device, id};
    nameIndex_.put(devices_.back().name, ref);
    ipIndex_.put(devices_.back().ip, ref);
    return id;
}

bool Network::changeGateway(int deviceId, int gateway) {
    if (deviceId < 0 || deviceId >= deviceCount() || !validRouter(gateway)) return false;
    auto& device = devices_[deviceId];
    if (device.gatewayRouter == gateway) return true;
    auto ip = freeDeviceIp(gateway);
    if (ip.empty()) return false;

    ipIndex_.put(ip, {NodeKind::Device, deviceId});
    ipIndex_.erase(device.ip);
    device.ip = std::move(ip);
    device.gatewayRouter = gateway;
    return true;
}

bool Network::canConnect(int a, int b) const {
    if (!validRouter(a) || !validRouter(b) || a == b ||
        graph_.edgeCount() >= addressing::transitCapacity) return false;
    for (const auto& edge : graph_.neighbors(a))
        if (edge.to == b) return false;
    return true;
}

int Network::addLink(int a, int b, double cost) {
    if (!canConnect(a, b) || !std::isfinite(cost) || cost <= 0 || cost >= LEGACY_COST_LIMIT) return NO_ID;
    return registerLink(graph_.addEdge(a, b, cost));
}

int Network::addLink(int a, int b, LinkSettings settings) {
    if (settings.legacyCost) return addLink(a, b, *settings.legacyCost);
    if (!canConnect(a, b) || !settings.valid()) return NO_ID;
    return registerLink(graph_.addEdge(a, b, settings));
}

int Network::registerLink(int id) {
    const auto& link = graph_.link(id);
    const auto subnet = addressing::transit(id);
    ipIndex_.put(subnet.first, {NodeKind::Router, link.a});
    ipIndex_.put(subnet.second, {NodeKind::Router, link.b});
    router(link.a).outgoing.push_back({id, {}});
    router(link.b).outgoing.push_back({id, {}});
    return id;
}

void Network::recomputeRoutingTables() {
    for (auto& source : routers_) {
        const auto paths = dijkstra(graph_, source.id);
        RoutingTable table;
        table.set(source.id, source.id, 0);
        for (int dest = 0; dest < routerCount(); ++dest) {
            if (paths.prev[dest] == NO_ID) continue;
            int hop = dest;
            while (paths.prev[hop] != source.id) hop = paths.prev[hop];
            table.set(dest, hop, paths.dist[dest]);
        }
        source.table = std::move(table);
    }
}
