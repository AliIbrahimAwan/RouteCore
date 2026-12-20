// Packet: id, source/destination device and IP, ttl and the router ids visited so far.
#pragma once
#include <string>
#include <cstdint>
#include <vector>
#include "model/Types.h"

struct PacketRequest {
    int source;
    int destination;
    int sizeBytes = 1500;
    int count = 1;
    int intervalMs = 0;
    int ttl = DEFAULT_TTL;

    const char* validationError(int devices, int available) const {
        if (source < 0 || destination < 0 || source >= devices || destination >= devices)
            return "Unknown device";
        if (source == destination) return "Source and destination must differ";
        if (sizeBytes < 1 || sizeBytes > 65535) return "Size must be 1-65535 bytes";
        if (count < 1 || count > available) return "Count must be positive and fit remaining packet capacity";
        if (intervalMs < 0 || intervalMs > 10000) return "Interval must be 0-10000 ms";
        if (ttl < 1 || ttl > 255) return "TTL must be 1-255";
        return nullptr;
    }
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
    int ttlDrops = 0, noRouteDrops = 0, queueDrops = 0, linkDrops = 0;
    int peakQueued = 0;
    std::int64_t sentBytes = 0, deliveredBytes = 0, deliveredHops = 0;
    double totalDelayMs = 0, minDelayMs = 0, maxDelayMs = 0;
    double totalQueueMs = 0, totalTransmissionMs = 0, totalPropagationMs = 0;

    int completed() const { return delivered + dropped; }
    double deliveryPercent() const { return completed() ? 100.0 * delivered / completed() : 0; }
    double lossPercent() const { return completed() ? 100.0 * dropped / completed() : 0; }
    double throughputMbps() const { return timeMs > 0 ? deliveredBytes * 0.008 / timeMs : 0; }
    double averageHops() const { return delivered ? double(deliveredHops) / delivered : 0; }
    double averageQueueMs() const { return delivered ? totalQueueMs / delivered : 0; }
    double averageTransmissionMs() const { return delivered ? totalTransmissionMs / delivered : 0; }
    double averagePropagationMs() const { return delivered ? totalPropagationMs / delivered : 0; }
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
