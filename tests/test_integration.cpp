#include <doctest/doctest.h>
#include "NetworkService.h"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>

namespace {
namespace fs = std::filesystem;
struct Run {
    NetworkService sim;
    std::string error;
    fs::path dir = fs::temp_directory_path() /
        ("integration " + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));

    Run() { REQUIRE(fs::create_directory(dir)); }
    ~Run() {
        std::error_code ignored;
        for (auto file : {"input.txt", "bridge.txt", "batch.txt"}) fs::remove(dir / file, ignored);
        fs::remove(dir, ignored);
    }
    std::string input(const std::string& text) {
        const auto path = dir / "input.txt";
        std::ofstream out(path, std::ios::binary);
        out << text;
        out.close();
        REQUIRE(out.good());
        return path.u8string();
    }
    void finish() {
        for (int i = 0; !sim.simulationIdle() && i < 1000; ++i) {
            const auto previous = sim.stats().timeMs;
            sim.step();
            const auto& s = sim.stats();
            REQUIRE(s.timeMs >= previous);
            REQUIRE(s.sent + s.scheduled == s.completed() + s.active());
            REQUIRE(s.dropped == s.linkDrops + s.ttlDrops + s.noRouteDrops + s.queueDrops);
        }
        REQUIRE(sim.simulationIdle());
        CHECK(sim.motions().empty());
    }
};
}

TEST_CASE_FIXTURE(Run, "A failed bridge survives saving, recovery restores connectivity and the same batch replays") {
    const auto network = (dir / "bridge.txt").u8string();
    const auto batch = (dir / "batch.txt").u8string();
    REQUIRE(sim.loadFile(SAMPLE_DIR "/sample_disconnected.txt", error));
    REQUIRE(sim.restoreLink(3).regainedPairs.size() == 9);
    REQUIRE(sim.loadPacketFile(SAMPLE_DIR "/packets_failure.txt", error));
    sim.step();
    REQUIRE(sim.stats().active() == 5);
    CHECK(sim.failLink(3).lostPairs.size() == 9);
    REQUIRE(sim.saveFile(network, error));
    REQUIRE(sim.savePacketFile(batch, error));
    CHECK(sim.stats().active() == 5);
    finish();
    CHECK(sim.stats().dropped == 3);
    CHECK(sim.stats().delivered == 2);
    REQUIRE(sim.loadFile(network, error));
    CHECK_FALSE(sim.hasPacketBatch());
    CHECK(sim.stats().sent == 0);
    CHECK(sim.log().all().empty());
    CHECK_FALSE(sim.network().graph().link(3).up);
    const auto forest = sim.runMstComparison();
    CHECK(forest.sameTotalCost);
    CHECK(forest.prim.componentCount == 2);
    RouteEntry route;
    CHECK_FALSE(sim.routingTable(0).lookup(4, route));
    REQUIRE(sim.restoreLink(3).regainedPairs.size() == 9);
    CHECK(sim.routingTable(0).lookup(4, route));
    CHECK(sim.runKruskal().componentCount == 1);
    REQUIRE(sim.loadPacketFile(batch, error));
    finish();
    CHECK(sim.stats().delivered == 5);
    CHECK(sim.stats().dropped == 0);
}

TEST_CASE_FIXTURE(Run, "Large valid legacy weights still route over multiple hops") {
    REQUIRE(sim.loadFile(input("ROUTERS 3\nA 192.168.1.1\nB 192.168.2.1\nC 192.168.3.1\n"
        "DEVICES 2\nX 192.168.1.10 PC A\nY 192.168.3.10 SERVER C\n"
        "LINKS 2\nA B 800000000\nB C 800000000\n"), error));
    RouteEntry route;
    REQUIRE(sim.routingTable(0).lookup(2, route));
    CHECK(route.totalCost == 1600000000.);
    REQUIRE(sim.sendPacket(0, 1) != NO_ID);
    finish();
    CHECK(sim.stats().delivered == 1);
    CHECK(sim.failLink(1).lostPairs.size() == 2);
    CHECK(sim.restoreLink(1).regainedPairs.size() == 2);
}

TEST_CASE_FIXTURE(Run, "A maximum burst drains and the released slots support another batch") {
    REQUIRE(sim.loadFile(SAMPLE_DIR "/sample_with_devices.txt", error));
    REQUIRE(sim.loadPacketFile(input("PC1 Phone1 65535 10000 0 255"), error));
    CHECK_FALSE(sim.loadPacketFile(SAMPLE_DIR "/packets_demo.txt", error));
    CHECK(sim.stats().scheduled == 10000);
    finish();
    CHECK(sim.stats().sentBytes == 655350000);
    CHECK(sim.stats().peakQueued == 50);
    CHECK(sim.stats().queueDrops == 9949);
    CHECK(sim.stats().delivered == 51);
    REQUIRE(sim.loadPacketFile(SAMPLE_DIR "/packets_demo.txt", error));
    finish();
    CHECK(sim.stats().delivered == 62);
    CHECK(sim.stats().queueDrops == 9949);
}

TEST_CASE_FIXTURE(Run, "Malformed text cannot replace the topology or inject a partial batch") {
    REQUIRE(sim.loadFile(SAMPLE_DIR "/sample_with_devices.txt", error));
    REQUIRE(sim.sendPacket(0, 2) != NO_ID);
    sim.step();
    for (const auto& row : {"\"A\"192.168.1.1", "\xff 192.168.1.1", "\xed\xa0\x80 192.168.1.1"}) {
        CHECK_FALSE(sim.loadFile(input(std::string("ROUTERS 1\n") + row + "\nLINKS 0\n"), error));
        CHECK(error.find("Line 2:") == 0);
    }
    for (const auto& row : {"\"PC1\"\"PC2\" 1 1 1 1", "\x1a", "\xc0\x80 PC2 1 1 1 1"}) {
        CHECK_FALSE(sim.loadPacketFile(input(std::string("PC1 PC2 1 1 0 1\n") + row), error));
        CHECK(error.find("Line 2:") == 0);
    }
    CHECK(sim.stats().active() == 1);
    finish();
    CHECK(sim.stats().delivered == 1);
}

TEST_CASE_FIXTURE(Run, "UTF-8 device names and quoted identifiers survive scenario replay") {
    REQUIRE(sim.loadFile(input(u8"\ufeffROUTERS 1\r\nR 192.168.1.1\r\nDEVICES 2\r\n"
        u8"\"Caf\u00e9 #1\" 192.168.1.10 PC R\r\n\U0001f4bb 192.168.1.11 MOBILE R\r\nLINKS 0\r\n"), error));
    REQUIRE(sim.loadPacketFile(input(u8"\"Caf\u00e9 #1\" \U0001f4bb 1 1 0 1"), error));
    const auto path = (dir / "batch.txt").u8string();
    REQUIRE(sim.savePacketFile(path, error));
    sim.resetSimulation();
    REQUIRE(sim.loadPacketFile(path, error));
    finish();
    CHECK(sim.stats().delivered == 1);
    CHECK(sim.stats().timeMs == 0);
    CHECK(sim.stats().throughputMbps() == 0);
}

TEST_CASE_FIXTURE(Run, "Routing, failure reports, cabling and traffic agree for all four-router link states") {
    for (int i = 0; i < 4; ++i) {
        const auto id = std::to_string(i);
        const auto lan = "192.168." + id + ".";
        REQUIRE(sim.addRouter("R" + id, lan + "1", 0, 0) == i);
        REQUIRE(sim.addDevice("D" + id, lan + "10", DeviceType::PC, i, 0, 0) == i);
    }
    const int bandwidth[] = {100, 1000, 500, 2500, 10000, 250};
    int edge = 0;
    for (int a = 0; a < 4; ++a)
        for (int b = a + 1; b < 4; ++b) {
            REQUIRE(sim.addLink(a, b, {100, bandwidth[edge]}, false) == edge);
            ++edge;
        }
    sim.recomputeRoutes();
    bool connected[4][4] = {};
    for (int n = 0; n < 64; ++n) {
        // Gray code changes exactly one link per transition.
        const int mask = n ^ (n >> 1);
        CAPTURE(mask);
        sim.resetSimulation();
        ReachabilityReport report;
        double cost[4][4] = {};
        for (int a = 0; a < 4; ++a)
            for (int b = 0; b < 4; ++b) cost[a][b] = a == b ? 0 : INF_COST;
        for (int i = 0; i < 6; ++i) {
            const auto& link = sim.network().graph().link(i);
            const bool up = (mask & (1 << i)) != 0;
            if (link.up != up) report = up ? sim.restoreLink(i) : sim.failLink(i);
            if (up) cost[link.a][link.b] = cost[link.b][link.a] = 10000.0 / bandwidth[i];
        }
        // Independent all-pairs calculation for comparison with the simulator's Dijkstra tables.
        for (int k = 0; k < 4; ++k)
            for (int i = 0; i < 4; ++i)
                for (int j = 0; j < 4; ++j)
                    cost[i][j] = std::min(cost[i][j], cost[i][k] + cost[k][j]);

        std::vector<std::pair<int,int>> lost, regained;
        int components = 0, deliveries = 0;
        for (int a = 0; a < 4; ++a) {
            bool first = true;
            for (int b = 0; b < 4; ++b) {
                if (a == b) continue;
                const bool reachable = cost[a][b] != INF_COST;
                if (b < a && reachable) first = false;
                if (a < b && connected[a][b] != reachable)
                    (reachable ? regained : lost).emplace_back(a, b);
                connected[a][b] = reachable;
                RouteEntry route;
                REQUIRE(sim.routingTable(a).lookup(b, route) == reachable);
                if (reachable) {
                    CHECK(route.totalCost == cost[a][b]);
                    ++deliveries;
                }
            }
            if (first) ++components;
        }
        CHECK(report.lostPairs == lost);
        CHECK(report.regainedPairs == regained);
        const auto mst = sim.runMstComparison();
        CHECK(mst.sameTotalCost);
        CHECK(mst.prim.componentCount == components);
        CHECK(mst.kruskal.componentCount == components);
        CHECK(mst.prim.totalCost == 100 * (4 - components));
        for (int a = 0; a < 4; ++a)
            for (int b = 0; b < 4; ++b)
                if (a != b) REQUIRE(sim.sendPacket(a, b) != NO_ID);
        finish();
        CHECK(sim.stats().delivered == deliveries);
        CHECK(sim.stats().noRouteDrops == 12 - deliveries);
    }
}
