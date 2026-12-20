#include <doctest/doctest.h>
#include "NetworkService.h"
#include "io/TopologyIO.h"
#include <chrono>
#include <filesystem>
#include <fstream>

namespace {
namespace fs = std::filesystem;
struct TopologyFile {
    fs::path path = fs::temp_directory_path() /
        ("router test " + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".txt");
    std::string error;
    Network net;
    ~TopologyFile() {
        std::error_code ignored;
        fs::remove(path, ignored);
    }
    void write(const std::string& text) {
        std::ofstream out(path);
        out << text;
        out.close();
        REQUIRE(out.good());
    }
};
}

TEST_CASE_FIXTURE(TopologyFile, "Saving and replacing a file round trips physical and legacy links") {
    write("previous content");
    net.addRouter("North #1", "192.168.1.1", -11.25, 18.5);
    net.addRouter("B");
    net.addRouter("C");
    net.router(0).setQueueCapacity(7);
    net.addDevice("Web server", "192.168.1.10", DeviceType::SERVER, 0, 100, -10);
    net.addLink(0, 1, {450, 6000});
    net.addLink(1, 2, 2.75);
    net.graph().setLinkUp(1, false);
    REQUIRE(saveTopology(path.u8string(), net, error));
    Network copy;
    REQUIRE(loadTopology(path.u8string(), copy, error));
    CHECK(error.empty());
    REQUIRE(copy.routerCount() == 3);
    CHECK(copy.routerByName("North #1") == 0);
    CHECK(copy.router(0).x == -11.25);
    CHECK(copy.router(0).queueCapacity == 7);
    REQUIRE(copy.deviceCount() == 1);
    CHECK(copy.device(0).name == "Web server");
    CHECK_UNARY(copy.device(0).type == DeviceType::SERVER);
    CHECK(copy.device(0).gatewayRouter == 0);
    CHECK(copy.device(0).y == -10);
    REQUIRE(copy.graph().edgeCount() == 2);
    REQUIRE(copy.graph().link(0).settings.has_value());
    CHECK(copy.graph().link(0).settings->distanceM == 450);
    CHECK(copy.graph().link(0).settings->bandwidthMbps == 6000);
    CHECK_FALSE(copy.graph().link(1).up);
    CHECK_FALSE(copy.graph().link(1).settings.has_value());
    CHECK(copy.graph().link(1).cost == 2.75);
    RouteEntry route;
    CHECK(copy.router(0).table.lookup(1, route));
    CHECK_FALSE(copy.router(0).table.lookup(2, route));
    NodeRef ref;
    CHECK(copy.findByIp("192.168.1.10", ref));
    CHECK(copy.findByIp("10.0.0.1", ref));
}

TEST_CASE_FIXTURE(TopologyFile, "BOM, blank lines, comments and optional coordinates") {
    write("\xef\xbb\xbf# comment\n  ROUTERS 2\n\nA 192.168.1.1 # LAN\nB 192.168.2.1\n"
          "DEVICES 1\nPC 192.168.1.10 PC A\nLINKS 1\nA B 4\n");
    REQUIRE(loadTopology(path.u8string(), net, error));
    CHECK(net.router(0).x != net.router(1).x);
    CHECK(net.device(0).y != net.router(0).y);
    CHECK(net.graph().link(0).cost == 4);
    write("ROUTERS 0\nLINKS 0\n");
    REQUIRE(loadTopology(path.u8string(), net, error));
    CHECK(net.routerCount() == 0);
}

TEST_CASE_FIXTURE(TopologyFile, "Invalid input reports physical lines and preserves the loaded network") {
    net.addRouter("Original");
    const std::string routers = "ROUTERS 2\nA 192.168.1.1\nB 192.168.2.1\n";
    const std::vector<std::string> bad{
        "", "ROUTERS -1", "ROUTERS 257", "ROUTERS 1\nA 192.168.1.1 2\nLINKS 0",
        "ROUTERS 1\nA 192.168.1.1 0 0 0\nLINKS 0",
        "ROUTERS 1\nA 192.168.1.1 nan 0\nLINKS 0",
        "ROUTERS 2\nA 192.168.1.1\nA 192.168.2.1\nLINKS 0",
        routers + "DEVICES 1\nD 192.168.1.10 PC X\nLINKS 0",
        routers + "DEVICES 1\nD 192.168.2.10 PC A\nLINKS 0",
        routers + "DEVICES 1\nD 192.168.1.10 BAD A\nLINKS 0",
        routers + "LINKS 1\nA A 1", routers + "LINKS 1\nA C 1",
        routers + "LINKS 1\nA B 0", routers + "LINKS 1\nA B 50 10001",
        routers + "LINKS 1\nA B 50 1 UP extra", routers + "LINKS 1\nA B 50 10 BAD",
        routers + "LINKS 1\nA B 1.5x", routers + "LINKS 1\n", routers + "LINKS 0\njunk",
        "ROUTERS 3\nA 192.168.1.1\nB 192.168.2.1\nC 192.168.3.1\nLINKS 2\nA B 1\nB A 2"};
    for (const auto& text : bad) {
        CAPTURE(text);
        write(text);
        CHECK_FALSE(loadTopology(path.u8string(), net, error));
        CHECK(error.find("Line ") == 0);
        CHECK(net.routerByName("Original") == 0);
        CHECK(net.routerCount() == 1);
    }
    write(routers + "# a comment\n\nLINKS 1\nA B 0 10");
    CHECK_FALSE(loadTopology(path.u8string(), net, error));
    CHECK(error.find("Line 7:") == 0);
}

TEST_CASE_FIXTURE(TopologyFile, "Missing paths fail cleanly") {
    CHECK_FALSE(loadTopology(path.u8string(), net, error));
    CHECK_FALSE(error.empty());
    CHECK_FALSE(saveTopology((path / "missing.txt").u8string(), net, error));
    CHECK_FALSE(error.empty());
}

TEST_CASE_FIXTURE(TopologyFile, "Service loads samples and resets traffic only on success") {
    NetworkService service;
    const std::string data = SAMPLE_DIR;
    REQUIRE(service.loadFile(data + "/sample_small.txt", error));
    CHECK(service.runPrim().totalCost == 11);
    REQUIRE(service.loadFile(data + "/sample_with_devices.txt", error));
    CHECK(service.runKruskal().totalCost == 550);
    REQUIRE(service.sendPacket(0, 2) != NO_ID);
    service.step();
    REQUIRE(service.saveFile(path.u8string(), error));
    CHECK_FALSE(service.simulationIdle());
    write("invalid");
    CHECK_FALSE(service.loadFile(path.u8string(), error));
    CHECK_FALSE(service.simulationIdle());
    REQUIRE(service.loadFile(data + "/sample_medium.txt", error));
    CHECK(service.simulationIdle());
    CHECK(service.stats().sent == 0);
    CHECK(service.network().routerCount() == 12);
    CHECK(service.network().deviceCount() == 6);
    CHECK(service.runPrim().componentCount == 1);
    REQUIRE(service.loadFile(data + "/sample_disconnected.txt", error));
    CHECK(service.runPrim().componentCount == 2);
    CHECK(service.restoreLink(3).regainedPairs.size() == 9);
}

TEST_CASE_FIXTURE(TopologyFile, "Invalid canvas positions cannot overwrite a valid file") {
    write("ROUTERS 0\nLINKS 0\n");
    net.addRouter("A");
    net.router(0).x = 1000001;
    CHECK_FALSE(saveTopology(path.u8string(), net, error));
    CHECK_FALSE(error.empty());
    REQUIRE(loadTopology(path.u8string(), net, error));
    CHECK(net.routerCount() == 0);
}
