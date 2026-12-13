// Packet: id, source/destination device and IP, ttl and the router ids visited so far.
#pragma once
#include <string>
#include <vector>
#include "model/Types.h"

struct Packet {
    int id = NO_ID;
    int srcDevice = NO_ID;
    int dstDevice = NO_ID;
    std::string srcIp;
    std::string dstIp;
    int ttl = DEFAULT_TTL;
    std::vector<int> path;       // router ids visited, in order
};
