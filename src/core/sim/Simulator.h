#pragma once
#include <cstdint>
#include <tuple>
#include "ds/MinHeap.h"
#include "model/Network.h"
#include "sim/EventLog.h"
#include "sim/FailureManager.h"

class Simulator {
public:
    Simulator(Network& net, EventLog& log);
    int sendPacket(int srcDevice, int dstDevice);
    int sendPackets(const PacketRequest& request); // first packet ID or NO_ID
    void step(); // process all events at the next simulated timestamp
    std::vector<PacketMotion> motions() const;
    double nextDelayMs() const;
    void reset();
    ReachabilityReport setLinkUp(int linkId, bool up);
    bool idle() const { return stats_.active() == 0; }
    const std::vector<PacketRequest>& lastBatch() const { return batch_; }
    int tick() const { return tick_; }
    int deliveredCount() const { return stats_.delivered; }
    int droppedCount() const { return stats_.dropped; }
    const SimulationStats& stats() const { return stats_; }
    const std::vector<Packet>& delivered() const { return delivered_; }

private:
    // Release transmitters before processing arrivals and new traffic at the same instant.
    enum class Phase { Finish, Arrive, Inject };
    using Time = std::int64_t; // picoseconds
    using Key = std::tuple<Time, Phase, int>;
    struct Pending {
        Packet packet;
        int linkId;
        int nextHop;
        Phase phase;
        Time start, end;
    };

    void schedule(Time time, Phase phase, Packet packet, int link = NO_ID, int next = NO_ID);
    void forward(Packet packet);
    void transmit(Packet packet, OutgoingQueue& queue, int next);
    void finish(Pending event);
    void record(const Packet& packet, EventType type, const std::string& message);
    void drop(const Packet& packet, EventType reason, const std::string& message);

    Network& net_;
    EventLog& log_;
    SimulationStats stats_;
    Time now_ = 0;
    int tick_ = 0;
    int batchTick_ = 0;
    std::vector<PacketRequest> batch_;
    int nextPacketId_ = 0;
    MinHeap<Key> events_{SimulationStats::maxActive};
    std::vector<Pending> slots_;
    std::vector<int> freeSlots_;
    std::vector<Packet> delivered_;
};
