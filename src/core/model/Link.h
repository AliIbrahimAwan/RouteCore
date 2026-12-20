// Link between two ROUTERS: id, endpoints, cost, up/down. Devices are never part of a Link.
#pragma once

#include <optional>

struct LinkSettings {
    int distanceM = 100;
    int bandwidthMbps = 100;
    std::optional<double> legacyCost; // carried by the canvas until the link is reconfigured
    static constexpr int referenceMbps = 10000;
    static constexpr int propagationMs = 5;
    static constexpr int maxDistanceM = 100000;
    bool valid() const {
        return distanceM >= 1 && distanceM <= maxDistanceM &&
               bandwidthMbps >= 1 && bandwidthMbps <= referenceMbps;
    }
    double routingCost() const { return legacyCost.value_or(double(referenceMbps) / bandwidthMbps); }
};

struct Link {
    int id = -1;
    int a = -1;       // router id
    int b = -1;       // router id
    double cost = 1;
    bool up = true;
    std::optional<LinkSettings> settings; // absent for legacy cost-only edges

    double cablingWeight() const { return settings ? settings->distanceM : cost; }
};
