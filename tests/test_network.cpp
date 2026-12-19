#include <doctest/doctest.h>
#include "model/Network.h"
#include <stdexcept>

TEST_CASE("Network keeps names, LANs and dense graph IDs consistent") {
    Network net;
    CHECK(net.addRouter("A", "192.168.3.1", 15, 30) == 0);
    CHECK(net.addRouter("A") == NO_ID);
    CHECK(net.addRouter("B", "192.168.3.1") == NO_ID);
    CHECK(net.addRouter("B", "192.168.256.1") == NO_ID);
    CHECK(net.addRouter("B", "192.168.1.2") == NO_ID);
    CHECK(net.addRouter("B") == 1);
    CHECK(net.router(1).ip == "192.168.1.1");
    CHECK(net.router(0).x == 15);
    CHECK(net.routerByName("B") == 1);
    CHECK(net.addDevice("A", DeviceType::PC, 1) == NO_ID);
    CHECK(net.addDevice("D", DeviceType::PC, -1) == NO_ID);
    for (const auto* ip : {"192.168.3.10", "192.168.1.0", "192.168.1.1", "192.168.1.255",
                           "192.168.1.010", "192.168.1.10x", "10.0.0.1"})
        CHECK(net.addDevice("D", ip, DeviceType::PC, 1) == NO_ID);
    REQUIRE(net.addDevice("D", "192.168.1.2", DeviceType::PC, 1, 20, 35) == 0);
    CHECK(net.addDevice("E", "192.168.1.2", DeviceType::PC, 1) == NO_ID);
    CHECK(net.routerByName("D") == NO_ID);
    CHECK(net.addRouter("D") == NO_ID);
    const Network& view = net;
    CHECK(view.devices().size() == 1);
    CHECK(view.device(0).y == 35);
    CHECK(view.routers().size() == 2);
    CHECK(view.graph().nodeCount() == 2);
    CHECK_THROWS_AS(view.device(1), std::out_of_range);
    CHECK_THROWS_AS(view.router(-1), std::out_of_range);
}

TEST_CASE("Link configuration retains physical metrics and indexes both WAN interfaces") {
    Network net;
    net.addRouter("A");
    net.addRouter("B");
    CHECK(net.addLink(0, 0, 1) == NO_ID);
    CHECK(net.addLink(0, 2, 1) == NO_ID);
    CHECK(net.addLink(0, 1, -1) == NO_ID);
    CHECK(net.addLink(0, 1, {0, 100}) == NO_ID);
    CHECK(net.addLink(0, 1, {10, 10001}) == NO_ID);
    REQUIRE(net.addLink(1, 0, {450, 6000}) == 0);
    CHECK(net.addLink(0, 1, 2) == NO_ID);
    const auto& edge = net.graph().link(0);
    REQUIRE(edge.settings.has_value());
    CHECK(edge.settings->distanceM == 450);
    CHECK(edge.settings->bandwidthMbps == 6000);
    CHECK(edge.cost == doctest::Approx(10000.0 / 6000));
    NodeRef ref;
    REQUIRE(net.findByIp("10.0.0.1", ref));
    CHECK(ref.kind == NodeKind::Router);
    CHECK(ref.id == 1);
    REQUIRE(net.findByIp("10.0.0.2", ref));
    CHECK(ref.id == 0);
    REQUIRE(net.findByIp("192.168.1.1", ref));
    CHECK(ref.id == 0);
    net.clear();
    CHECK(net.routerCount() == 0);
    CHECK(net.graph().edgeCount() == 0);
    CHECK_FALSE(net.findByIp("10.0.0.1", ref));
    CHECK_FALSE(net.findByIp("192.168.1.1", ref));
    CHECK(net.addRouter("A") == 0);
}

TEST_CASE("Each direction has an independent bounded FIFO") {
    Network net;
    net.addRouter("A");
    net.addRouter("B");
    net.addRouter("C");
    net.addLink(0, 1, 1);
    net.addLink(0, 2, 2);
    auto& router = net.router(0);
    CHECK(router.queueCapacity == 50);
    CHECK_FALSE(router.setQueueCapacity(0));
    CHECK_FALSE(router.setQueueCapacity(10001));
    REQUIRE(router.setQueueCapacity(2));
    Packet packet;
    packet.id = 1;
    CHECK(router.enqueueForLink(0, packet));
    packet.id = 2;
    CHECK(router.enqueueForLink(0, packet));
    CHECK_FALSE(router.setQueueCapacity(1));
    CHECK_FALSE(router.enqueueForLink(0, packet));
    CHECK_FALSE(router.enqueueForLink(9, packet));
    CHECK(router.enqueueForLink(1, packet));
    CHECK(net.router(1).enqueueForLink(0, packet));
    CHECK(router.outgoing.at(0).packets.dequeue().id == 1);
    CHECK(router.outgoing.at(0).packets.dequeue().id == 2);
}

TEST_CASE("Routing table updates replace entries and preserve sparse lookups") {
    RoutingTable table;
    RouteEntry route;
    table.set(5, 2, 4);
    table.set(5, 3, 2.5);
    CHECK(table.entries().size() == 1);
    CHECK_FALSE(table.lookup(1, route));
    REQUIRE(table.lookup(5, route));
    CHECK(route.nextHop == 3);
    CHECK(route.totalCost == 2.5);
    table.clear();
    CHECK_FALSE(table.lookup(5, route));
}

TEST_CASE("All routers recompute fractional routes after link failures and recovery") {
    Network net;
    net.recomputeRoutingTables();
    for (const auto* name : {"A", "B", "C", "D"}) net.addRouter(name);
    net.addLink(0, 1, {100, 8000});
    net.addLink(1, 2, 1);
    net.addLink(0, 2, 3);
    net.recomputeRoutingTables();
    RouteEntry route;
    for (const auto& router : net.routers()) {
        REQUIRE(router.table.lookup(router.id, route));
        CHECK(route.nextHop == router.id);
        CHECK(route.totalCost == 0);
    }
    REQUIRE(net.router(0).table.lookup(2, route));
    CHECK(route.nextHop == 1);
    CHECK(route.totalCost == 2.25);
    CHECK_FALSE(net.router(0).table.lookup(3, route));
    net.graph().setLinkUp(1, false);
    net.recomputeRoutingTables();
    REQUIRE(net.router(0).table.lookup(2, route));
    CHECK(route.nextHop == 2);
    net.graph().setLinkUp(2, false);
    net.recomputeRoutingTables();
    CHECK_FALSE(net.router(0).table.lookup(2, route));
    CHECK_FALSE(net.router(2).table.lookup(0, route));
    net.graph().setLinkUp(1, true);
    net.recomputeRoutingTables();
    REQUIRE(net.router(2).table.lookup(0, route));
    CHECK(route.nextHop == 1);
}
