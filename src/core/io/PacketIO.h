#pragma once
#include "model/Network.h"
#include "model/Packet.h"

// One simultaneous request per line: source destination bytes count intervalMs ttl.
bool loadPackets(const std::string& path, const Network& net, int available,
                 std::vector<PacketRequest>& requests, std::string& error);
bool savePackets(const std::string& path, const Network& net,
                 const std::vector<PacketRequest>& requests, std::string& error);
