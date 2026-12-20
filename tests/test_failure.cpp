#include <doctest/doctest.h>
#include "NetworkService.h"
#include <stdexcept>

namespace {
using Pairs = std::vector<std::pair<int, int>>;

struct Chain {
    Network net;
    EventLog log;
    FailureManager manager{net, log};

    Chain() {
        for (const auto* name : {"A", "B", "C", "D", "Isolated"}) net.addRouter(name);
        net.addLink(0, 1, 1);
        net.addLink(1, 2, 1);
        net.addLink(2, 3, 1);
    }
};
}

TEST_CASE_FIXTURE(Chain, "Bridge failure reports each newly unreachable pair once without prior routes") {
    const Pairs expected{{0, 2}, {0, 3}, {1, 2}, {1, 3}};
    const auto failure = manager.failLink(1);
    CHECK(failure.changed);
    CHECK(failure.lostPairs == expected);
    CHECK(failure.regainedPairs.empty());
    CHECK_FALSE(net.graph().link(1).up);
    RouteEntry route;
    CHECK_FALSE(net.router(3).table.lookup(0, route));
    CHECK(net.router(0).table.lookup(1, route));
    CHECK(net.router(4).table.lookup(4, route));

    const auto recovery = manager.restoreLink(1);
    CHECK(recovery.lostPairs.empty());
    CHECK(recovery.regainedPairs == expected);
    REQUIRE(net.router(3).table.lookup(0, route));
    CHECK(route.nextHop == 2);
    CHECK(route.totalCost == 3);
    CHECK_FALSE(net.router(4).table.lookup(0, route));
    REQUIRE(log.all().size() == 4);
    CHECK(log.all()[0].type == EventType::LinkFailed);
    CHECK(log.all()[1].type == EventType::RoutingRecomputed);
    CHECK(log.all()[2].type == EventType::LinkRestored);
    CHECK(log.all()[3].type == EventType::RoutingRecomputed);
}

TEST_CASE_FIXTURE(Chain, "Backup route changes next hop without losing connectivity") {
    net.addLink(0, 3, 9.5);
    const auto failure = manager.failLink(0);
    CHECK(failure.changed);
    CHECK(failure.lostPairs.empty());
    CHECK(failure.regainedPairs.empty());
    RouteEntry route;
    REQUIRE(net.router(0).table.lookup(3, route));
    CHECK(route.nextHop == 3);
    CHECK(route.totalCost == 9.5);
    CHECK(manager.restoreLink(0).regainedPairs.empty());
    REQUIRE(net.router(0).table.lookup(3, route));
    CHECK(route.nextHop == 1);
    CHECK(route.totalCost == 3);
}

TEST_CASE_FIXTURE(Chain, "Multiple outages compare against the immediately preceding state") {
    manager.failLink(1);
    const Pairs split{{0, 1}};
    CHECK(manager.failLink(0).lostPairs == split);
    const Pairs partial{{1, 2}, {1, 3}};
    CHECK(manager.restoreLink(1).regainedPairs == partial);
    const Pairs finalPairs{{0, 1}, {0, 2}, {0, 3}};
    CHECK(manager.restoreLink(0).regainedPairs == finalPairs);
}

TEST_CASE_FIXTURE(Chain, "Repeated and invalid transitions preserve state and event history") {
    CHECK_FALSE(manager.restoreLink(0).changed);
    CHECK(log.all().empty());
    manager.failLink(0);
    const auto repeated = manager.failLink(0);
    CHECK_FALSE(repeated.changed);
    CHECK(repeated.lostPairs.empty());
    CHECK(repeated.regainedPairs.empty());
    CHECK_THROWS_AS(manager.failLink(-1), std::out_of_range);
    CHECK_THROWS_AS(manager.restoreLink(3), std::out_of_range);
    CHECK_FALSE(net.graph().link(0).up);
    CHECK(log.all().size() == 2);
}

TEST_CASE("Service synchronizes reachability reports, traffic drops and simulation timestamps") {
    NetworkService service;
    service.addRouter("A", "192.168.1.1", 0, 0);
    service.addRouter("B", "192.168.2.1", 0, 0);
    service.addDevice("PC", "192.168.1.10", DeviceType::PC, 0, 0, 0);
    service.addDevice("Server", "192.168.2.10", DeviceType::SERVER, 1, 0, 0);
    const int link = service.addLink(0, 1, {100, 100});
    REQUIRE(service.sendPackets({0, 1, 1500, 3}) == 0);
    service.step();
    service.step();
    const auto before = service.log().all().size();
    const Pairs pair{{0, 1}};
    CHECK(service.failLink(link).lostPairs == pair);
    REQUIRE(service.log().all().size() >= before + 2);
    const auto& failure = service.log().all()[before];
    CHECK(failure.type == EventType::LinkFailed);
    CHECK(failure.tick == 2);
    CHECK(failure.timeMs == doctest::Approx(0.12));
    CHECK(service.stats().dropped == 3);
    CHECK(service.simulationIdle());
    CHECK(service.motions().empty());
    CHECK(service.restoreLink(link).regainedPairs == pair);
    REQUIRE(service.sendPacket(0, 1) != NO_ID);
    for (int i = 0; i < 3; ++i) service.step();
    CHECK(service.stats().delivered == 1);
    CHECK(service.stats().dropped == 3);
}
