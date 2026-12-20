// Load/save topologies from text files (lines starting with # are comments and must be skipped).
#pragma once
#include <string>
#include "model/Network.h"

/*
File format (sections in this order; DEVICES section is optional; x y are optional):

    ROUTERS <n>
    <name> <ip> [x y [queueCapacity]]                          (n lines)
    DEVICES <m>
    <name> <ip> <PC|MOBILE|SERVER> <gatewayRouterName> [x y]   (m lines)
    LINKS <k>
    <routerNameA> <routerNameB> <distanceM> <bandwidthMbps> [UP|DOWN]
    Legacy links: <routerNameA> <routerNameB> <cost> [UP|DOWN]
    Names containing whitespace may be double quoted. Paths are UTF-8.
*/

// Both return false and fill `error` (with line number if possible) on failure.
bool loadTopology(const std::string& path, Network& net, std::string& error);
bool saveTopology(const std::string& path, const Network& net, std::string& error);
