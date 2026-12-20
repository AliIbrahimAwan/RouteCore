// Facade: the ONLY entry point the GUI uses to talk to the core.
#pragma once
#include <string>
#include "algo/MstCompare.h"
#include "model/Network.h"
#include "model/RoutingTable.h"
#include "sim/EventLog.h"
#include "sim/FailureManager.h"
#include "sim/Simulator.h"

class NetworkService {
public:
    NetworkService();
    NetworkService(const NetworkService&) = delete;
    NetworkService& operator=(const NetworkService&) = delete;

    // ---- topology ----
    bool loadFile(const std::string& path, std::string& error);
    bool saveFile(const std::string& path, std::string& error);
    void clear();
    int addRouter(const std::string& name, const std::string& ip, double x, double y);
    int addDevice(const std::string& name, const std::string& ip, DeviceType type,
                  int gatewayRouter, double x, double y);
    int addLink(int routerA, int routerB, int cost);
    int addLink(int routerA, int routerB, LinkSettings settings, bool up = true);
    const Network& network() const;               // read-only view for drawing

    // Snapshot endpoints use dense router indices. Interface IDs stay stable across deletions.
    struct TransitLink {
        int id, a, b;
        double cost;
        bool up;
    };
    struct PrefixRoute {
        std::string destination, nextHop, outgoing;
        double cost;
    };
    static std::vector<PrefixRoute> prefixRoutes(int source,
        const std::vector<std::string>& gateways, const std::vector<TransitLink>& links);

    // ---- routing ----
    void recomputeRoutes();
    const RoutingTable& routingTable(int routerId) const;

    // ---- minimum cabling plan ----
    MstResult runPrim() const;
    MstResult runKruskal() const;
    MstComparison runMstComparison() const;

    // ---- packet simulation ----
    bool loadPacketFile(const std::string& path, std::string& error);
    bool savePacketFile(const std::string& path, std::string& error) const;
    bool hasPacketBatch() const { return !sim_.lastBatch().empty(); }
    int sendPacket(int srcDevice, int dstDevice);
    int sendPackets(const PacketRequest& request);
    bool setQueueCapacity(int routerId, int capacity);
    void setLinkUp(int linkId, bool up);
    const SimulationStats& stats() const;
    double nextDelayMs() const { return sim_.nextDelayMs(); }
    std::vector<PacketMotion> motions() const { return sim_.motions(); }
    const std::vector<Packet>& delivered() const;
    void step();
    void resetSimulation();
    bool simulationIdle() const;

    // ---- failures ----
    ReachabilityReport failLink(int linkId);
    ReachabilityReport restoreLink(int linkId);

    // ---- log ----
    EventLog& log();

private:
    Network net_;
    EventLog log_;
    Simulator sim_;
};
