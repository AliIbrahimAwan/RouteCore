// Tick-based engine: devices inject packets, routers forward them hop by hop using their routing tables.
#pragma once
#include <vector>
#include "model/Network.h"
#include "model/Packet.h"
#include "sim/EventLog.h"

class Simulator {
public:
    Simulator(Network& net, EventLog& log);

    // Creates a packet at srcDevice and puts it in its gateway router's inbox. Returns packet id.
    int sendPacket(int srcDevice, int dstDevice);

    // One tick: every router with a non-empty inbox forwards ONE packet one hop
    // (deliver to device / drop on TTL or no route / enqueue at next router).
    void step();

    bool idle() const;                 // true when no packet is waiting anywhere
    int tick() const;
    void reset();                      // clears queues, counters and tick

    int deliveredCount() const;
    int droppedCount() const;
    const std::vector<Packet>& delivered() const;

private:
    Network& net_;
    EventLog& log_;
    int tick_ = 0;
    int nextPacketId_ = 0;
    int dropped_ = 0;
    std::vector<Packet> delivered_;
};
