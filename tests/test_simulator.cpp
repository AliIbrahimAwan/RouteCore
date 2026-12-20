#include <doctest/doctest.h>
#include "NetworkService.h"

namespace {
struct Traffic {
    Network net;
    EventLog log;
    Simulator sim{net, log};

    Traffic() {
        for (int i = 0; i < 3; ++i) {
            net.addRouter("R" + std::to_string(i));
            net.addDevice("PC" + std::to_string(i), DeviceType::PC, i);
        }
        net.addLink(0, 1, {50, 100});
        net.addLink(1, 2, {300, 10});
    }

    void drain() {
        for (int i = 0; i < 100 && !sim.idle(); ++i) {
            sim.step();
            const auto& s = sim.stats();
            CHECK(s.active() == s.scheduled + s.sent - s.delivered - s.dropped);
        }
        REQUIRE(sim.idle());
    }

    int events(EventType type) const {
        int count = 0;
        for (const auto& event : log.all())
            if (event.type == type) ++count;
        return count;
    }
};
}

TEST_CASE_FIXTURE(Traffic, "Simultaneous traffic serializes while propagation overlaps") {
    REQUIRE(sim.sendPackets({0, 1, 1500, 3}) == 0);
    CHECK(sim.stats().scheduled == 3);
    sim.step();
    CHECK(sim.stats().timeMs == 0);
    CHECK(sim.stats().queued == 2);
    CHECK(sim.stats().transmitting == 1);
    sim.step();
    CHECK(sim.stats().timeMs == doctest::Approx(0.12));
    CHECK(sim.stats().inTransit == 1);
    CHECK(sim.stats().transmitting == 1);
    CHECK(sim.stats().queued == 1);
    drain();
    REQUIRE(sim.deliveredCount() == 3);
    for (int i = 0; i < 3; ++i) {
        const auto& packet = sim.delivered()[i];
        CHECK(packet.id == i);
        CHECK(packet.queueDelayMs == doctest::Approx(0.12 * i));
        CHECK(packet.deliveredAtMs == doctest::Approx(5.12 + 0.12 * i));
    }
    CHECK(sim.stats().averageDelayMs() == doctest::Approx(5.24));
}

TEST_CASE_FIXTURE(Traffic, "Each hop adds transmission and propagation and consumes one TTL") {
    sim.sendPackets({0, 2, 1500, 1, 0, 2});
    drain();
    REQUIRE(sim.deliveredCount() == 1);
    const auto& packet = sim.delivered().front();
    const std::vector<int> expected{0, 1, 2};
    CHECK(packet.path == expected);
    CHECK(packet.ttl == 0);
    CHECK(packet.transmissionDelayMs == doctest::Approx(1.32));
    CHECK(packet.propagationDelayMs == 10);
    CHECK(packet.deliveredAtMs == doctest::Approx(11.32));
    CHECK(events(EventType::PacketHop) == 2);
    sim.sendPackets({0, 2, 1500, 1, 0, 1});
    drain();
    CHECK(events(EventType::PacketDroppedTtl) == 1);
}

TEST_CASE_FIXTURE(Traffic, "A slow second hop queues packets independently") {
    sim.sendPackets({0, 2, 1500, 2});
    drain();
    REQUIRE(sim.deliveredCount() == 2);
    CHECK(sim.delivered()[1].queueDelayMs == doctest::Approx(1.2));
    CHECK(sim.delivered()[1].deliveredAtMs == doctest::Approx(12.52));
}

TEST_CASE_FIXTURE(Traffic, "Capacity counts waiting packets and both directions run concurrently") {
    net.router(1).setQueueCapacity(1);
    sim.sendPackets({1, 0, 1500, 4});
    sim.sendPacket(0, 1);
    sim.sendPacket(1, 2);
    sim.step();
    CHECK(sim.stats().transmitting == 3);
    CHECK(sim.stats().queued == 1);
    CHECK(events(EventType::PacketDroppedQueueFull) == 2);
    drain();
    CHECK(sim.deliveredCount() == 4);
    CHECK(sim.droppedCount() == 2);
}

TEST_CASE_FIXTURE(Traffic, "Transmission finishes before a simultaneous scheduled injection") {
    sim.sendPackets({0, 1, 12500, 3, 1});
    drain();
    REQUIRE(sim.deliveredCount() == 3);
    CHECK(events(EventType::PacketQueued) == 0);
    CHECK(sim.delivered().back().createdAtMs == 2);
    CHECK(sim.delivered().back().deliveredAtMs == 8);
    CHECK(sim.stats().averageDelayMs() == 6);
}

TEST_CASE_FIXTURE(Traffic, "Local delivery is immediate and unreachable destinations drop") {
    net.addDevice("local", DeviceType::SERVER, 0);
    sim.setLinkUp(1, false);
    sim.sendPacket(0, 3);
    sim.sendPacket(0, 2);
    drain();
    CHECK(sim.stats().timeMs == 0);
    CHECK(sim.deliveredCount() == 1);
    CHECK(events(EventType::PacketDroppedNoRoute) == 1);
    sim.setLinkUp(1, true);
    sim.sendPacket(0, 2);
    drain();
    CHECK(sim.deliveredCount() == 2);
}

TEST_CASE_FIXTURE(Traffic, "Failure cancels propagating and transmitting packets and reroutes waiters") {
    net.addLink(0, 2, {100, 5});
    sim.sendPackets({0, 1, 1500, 3});
    sim.step();
    sim.step();
    sim.setLinkUp(0, false);
    CHECK(events(EventType::PacketDroppedLinkDown) == 2);
    CHECK(sim.stats().transmitting == 1);
    sim.setLinkUp(0, true);
    drain();
    REQUIRE(sim.deliveredCount() == 1);
    const std::vector<int> path{0, 2, 1};
    CHECK(sim.delivered().front().path == path);
    CHECK(sim.delivered().front().queueDelayMs == doctest::Approx(0.12));
}

TEST_CASE_FIXTURE(Traffic, "Invalid requests and excess batches are rejected atomically") {
    CHECK(sim.sendPacket(-1, 0) == NO_ID);
    CHECK(sim.sendPacket(0, 0) == NO_ID);
    CHECK(sim.sendPacket(0, 3) == NO_ID);
    CHECK(sim.sendPackets({0, 1, 65536}) == NO_ID);
    CHECK(sim.sendPackets({0, 1, 1, 0}) == NO_ID);
    CHECK(sim.sendPackets({0, 1, 1, 1, 10001}) == NO_ID);
    CHECK(sim.sendPackets({0, 1, 1, 1, 0, 0}) == NO_ID);
    CHECK(sim.sendPackets({0, 1, 1, 10000}) == 0);
    CHECK(sim.sendPacket(0, 1) == NO_ID);
    sim.step();
    CHECK(sim.stats().active() == 51);
    CHECK(sim.droppedCount() == 9949);
    CHECK(sim.sendPacket(0, 1) == 10000);
}

TEST_CASE_FIXTURE(Traffic, "Reset clears queues, scheduled and in-flight packets and keeps listener") {
    int notifications = 0;
    log.setListener([&](const Event&) { ++notifications; });
    sim.sendPackets({0, 1, 1500, 4});
    sim.sendPackets({0, 1, 1500, 2, 10000});
    sim.step();
    sim.step();
    sim.reset();
    CHECK(sim.idle());
    CHECK(log.all().empty());
    CHECK(sim.stats().timeMs == 0);
    CHECK(net.router(0).outgoing.front().packets.empty());
    CHECK_FALSE(net.router(0).outgoing.front().transmitting);
    sim.step();
    CHECK(sim.tick() == 0);
    notifications = 0;
    CHECK(sim.sendPacket(0, 1) == 0);
    drain();
    CHECK(notifications == static_cast<int>(log.all().size()));
    CHECK(sim.deliveredCount() == 1);
}

TEST_CASE("Service retains precision for smallest packets and legacy cost-only links") {
    NetworkService service;
    service.addRouter("A", "192.168.1.1", 0, 0);
    service.addRouter("B", "192.168.2.1", 0, 0);
    service.addDevice("PC", "192.168.1.10", DeviceType::PC, 0, 0, 0);
    service.addDevice("Server", "192.168.2.10", DeviceType::SERVER, 1, 0, 0);
    SUBCASE("10 Gbps") {
        service.addLink(0, 1, {1, 10000});
        service.sendPackets({0, 1, 1});
        service.step();
        service.step();
        CHECK(service.stats().timeMs == doctest::Approx(0.0000008));
    }
    SUBCASE("Default 100 Mbps") {
        service.addLink(0, 1, 5);
        service.sendPacket(0, 1);
        service.step();
        service.step();
        CHECK(service.stats().timeMs == doctest::Approx(0.12));
    }
    service.step();
    CHECK(service.simulationIdle());
    CHECK(service.delivered().size() == 1);
}

TEST_CASE_FIXTURE(Traffic, "Canvas motion follows actual hops and stops on failure or reset") {
    sim.sendPacket(0, 2);
    CHECK(sim.motions().empty());
    sim.step();
    auto markers = sim.motions();
    REQUIRE(markers.size() == 1);
    CHECK(markers.front().from == 0);
    CHECK(markers.front().to == 1);
    CHECK(markers.front().transmitting);
    CHECK(markers.front().start == 0);
    const double boundary = markers.front().end;
    sim.step();
    markers = sim.motions();
    REQUIRE(markers.size() == 1);
    CHECK_FALSE(markers.front().transmitting);
    CHECK(markers.front().start == boundary);
    CHECK(markers.front().end == 1);
    sim.step();
    markers = sim.motions();
    REQUIRE(markers.size() == 1);
    CHECK(markers.front().from == 1);
    CHECK(markers.front().to == 2);
    sim.setLinkUp(1, false);
    CHECK(sim.motions().empty());
    sim.sendPacket(0, 1);
    sim.step();
    CHECK_FALSE(sim.motions().empty());
    sim.reset();
    CHECK(sim.motions().empty());
}

TEST_CASE_FIXTURE(Traffic, "Burst segments retain packet identity, size and physical event timing") {
    sim.sendPackets({0, 1, 1500});
    sim.sendPackets({0, 1, 3000});
    sim.step();
    CHECK(sim.nextDelayMs() == doctest::Approx(0.12));
    sim.step();
    const auto segments = sim.motions();
    REQUIRE(segments.size() == 2);
    CHECK(segments[0].packetId == 1);
    CHECK(segments[0].sizeBytes == 3000);
    CHECK(segments[1].packetId == 0);
    CHECK(segments[1].sizeBytes == 1500);
    CHECK(sim.nextDelayMs() == doctest::Approx(0.24));
    drain();
    CHECK(sim.nextDelayMs() == 0);
    CHECK(sim.stats().timeMs == doctest::Approx(5.36));
}

TEST_CASE_FIXTURE(Traffic, "Statistics measure delivered bytes and delay components in simulated time") {
    const auto& s = sim.stats();
    REQUIRE(sim.sendPackets({0, 1, 1500, 3}) != NO_ID);
    CHECK(s.sentBytes == 0);
    CHECK(s.throughputMbps() == 0);
    CHECK(s.lossPercent() == 0);
    sim.step();
    CHECK(s.sentBytes == 4500);
    CHECK(s.peakQueued == 2);
    CHECK(s.completed() == 0);
    drain();
    CHECK(s.deliveredBytes == 4500);
    CHECK(s.averageHops() == 1);
    CHECK(s.deliveryPercent() == 100);
    CHECK(s.averageQueueMs() == doctest::Approx(0.12));
    CHECK(s.averageTransmissionMs() == doctest::Approx(0.12));
    CHECK(s.averagePropagationMs() == 5);
    CHECK(s.minDelayMs == doctest::Approx(5.12));
    CHECK(s.averageDelayMs() == doctest::Approx(5.24));
    CHECK(s.maxDelayMs == doctest::Approx(5.36));
    CHECK(s.throughputMbps() == doctest::Approx(36.0 / 5.36));
    sim.reset();
    CHECK(s.peakQueued == 0);
    CHECK(s.deliveredBytes == 0);
    CHECK(s.averageDelayMs() == 0);
    CHECK(s.maxDelayMs == 0);
    CHECK(s.deliveryPercent() == 0);
}

TEST_CASE_FIXTURE(Traffic, "Loss excludes pending traffic and delay excludes dropped packets") {
    REQUIRE(net.router(0).setQueueCapacity(1));
    sim.sendPackets({0, 2, 1000, 3});
    sim.step();
    const auto& s = sim.stats();
    CHECK(s.queueDrops == 1);
    CHECK(s.lossPercent() == 100);
    CHECK(s.active() == 2);
    drain();
    CHECK(s.deliveryPercent() == doctest::Approx(200.0 / 3));
    CHECK(s.lossPercent() == doctest::Approx(100.0 / 3));
    CHECK(s.averageHops() == 2);
    CHECK(s.averagePropagationMs() == 10);
    CHECK(s.averageTransmissionMs() == doctest::Approx(0.88));
    CHECK(s.deliveredBytes == 2000);
    CHECK(s.sentBytes == 3000);
    CHECK(s.averageDelayMs() == doctest::Approx(s.averageQueueMs() +
          s.averageTransmissionMs() + s.averagePropagationMs()));
}

TEST_CASE_FIXTURE(Traffic, "Drop causes distinguish TTL, interrupted transmission and unreachable traffic") {
    sim.sendPackets({0, 2, 100, 1, 0, 1});
    drain();
    sim.sendPacket(0, 1);
    sim.step();
    sim.setLinkUp(0, false);
    sim.sendPacket(0, 1);
    drain();
    const auto& s = sim.stats();
    CHECK(s.ttlDrops == 1);
    CHECK(s.linkDrops == 1);
    CHECK(s.noRouteDrops == 1);
    CHECK(s.queueDrops == 0);
    CHECK(s.dropped == 3);
    CHECK(s.throughputMbps() == 0);
    sim.reset();
    CHECK(s.ttlDrops + s.linkDrops + s.noRouteDrops + s.queueDrops == 0);
}
