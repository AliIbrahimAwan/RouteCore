// Network: owns routers, devices, links (via Graph) and the IP -> node hash table.
#pragma once
#include <string>
#include <vector>
#include "ds/Graph.h"
#include "ds/HashTable.h"
#include "model/Device.h"
#include "model/Router.h"
#include "model/Types.h"

class Network {
public:
    void clear();

    // Each add* returns the new id (ids are 0,1,2,... in creation order, separate for routers/devices).
    int addRouter(const std::string& name);  // automatically choose a free LAN
    int addRouter(const std::string& name, const std::string& ip, double x = 0, double y = 0);
    int addDevice(const std::string& name, DeviceType type, int gatewayRouter);
    bool changeGateway(int deviceId, int gatewayRouter);
    int addDevice(const std::string& name, const std::string& ip, DeviceType type,
                  int gatewayRouter, double x = 0, double y = 0);
    int addLink(int routerA, int routerB, double cost);  // legacy cost-only link
    int addLink(int routerA, int routerB, LinkSettings settings);

    int routerCount() const;
    int deviceCount() const;
    Router& router(int id);
    const Router& router(int id) const;
    const Device& device(int id) const;
    const std::vector<Router>& routers() const;
    const std::vector<Device>& devices() const;
    Graph& graph();
    const Graph& graph() const;

    bool findByIp(const std::string& ip, NodeRef& out) const;   // hash-table lookup
    int deviceByName(const std::string& name) const;
    int routerByName(const std::string& name) const;            // NO_ID if missing

    // Runs Dijkstra from every router and fills every router's RoutingTable.
    void recomputeRoutingTables();

private:
    bool validRouter(int id) const;
    std::string freeDeviceIp(int gateway) const;
    bool canConnect(int a, int b) const;
    int registerLink(int id);

    HashTable<std::string, NodeRef> nameIndex_;
    std::vector<Router> routers_;
    std::vector<Device> devices_;
    Graph graph_;
    HashTable<std::string, NodeRef> ipIndex_;
};
