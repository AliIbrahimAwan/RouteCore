// Packet: id, source/destination device and IP, ttl and the router ids visited so far.
#pragma once
#include <string>
#include <vector>
#include "model/Types.h"

struct PacketRequest {
    int source;
    int destination;
    int sizeBytes = 1500;
    int count = 1;
    int intervalMs = 0;
    int ttl = DEFAULT_TTL;
};

// Fraction of a hop at the current event and at the next event, for playback.
struct PacketMotion {
    int from, to;
    double start, end;
    bool transmitting;
    int packetId, sizeBytes;
};

struct SimulationStats {
    static constexpr int maxActive = 10000;
    double timeMs = 0;
    int scheduled = 0, sent = 0, queued = 0, transmitting = 0, inTransit = 0;
    int delivered = 0, dropped = 0;
    double totalDelayMs = 0;
    int active() const { return scheduled + queued + transmitting + inTransit; }
    double averageDelayMs() const { return delivered ? totalDelayMs / delivered : 0; }
};

struct Packet {
    int id = NO_ID;
    int srcDevice = NO_ID;
    int dstDevice = NO_ID;
    std::string srcIp;
    std::string dstIp;
    int ttl = DEFAULT_TTL;
    int sizeBytes = 1500;
    double createdAtMs = 0, deliveredAtMs = -1;
    double queueDelayMs = 0, transmissionDelayMs = 0, propagationDelayMs = 0;
    double queuedAtMs = 0;
    std::vector<int> path;       // router ids visited, in order
};
