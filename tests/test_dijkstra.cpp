// Tests for Dijkstra: small hand-computed graphs, ties, unreachable, single node.
#include <doctest/doctest.h>

#include "NetworkService.h"
#include "model/Addressing.h"

TEST_CASE("Transit subnets roll over on four-address boundaries") {
    CHECK(addressing::transit(63).second == "10.0.0.254");
    CHECK(addressing::transit(64).network == "10.0.1.0/30");
    CHECK(addressing::transit(16384).first == "10.1.0.1");
}

TEST_CASE("Routes use fractional costs and the correct side of a stable transit link") {
    const std::vector<std::string> gateways{"192.168.1.1", "192.168.3.1", "192.168.4.1"};
    std::vector<NetworkService::TransitLink> links{
        {7, 1, 0, 1.25, true}, {8, 1, 2, 1, true}, {10, 0, 2, 2.5, true}};
    auto routes = NetworkService::prefixRoutes(0, gateways, links);
    REQUIRE(routes.size() == 5);
    CHECK(routes.front().destination == "192.168.1.0/24");
    CHECK(routes.back().destination == "192.168.4.0/24");
    CHECK(routes.back().nextHop == "10.0.0.29");
    CHECK(routes.back().outgoing == "WAN8 (10.0.0.30)");
    CHECK(routes.back().cost == 2.25);
    links[0].up = false;
    routes = NetworkService::prefixRoutes(0, gateways, links);
    CHECK(routes.back().nextHop == "10.0.0.42");
    links[2].up = false;
    routes = NetworkService::prefixRoutes(0, gateways, links);
    CHECK(routes.back().cost == INF_COST);
}
