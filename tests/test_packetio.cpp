#include <doctest/doctest.h>
#include "NetworkService.h"
#include "io/PacketIO.h"
#include <chrono>
#include <filesystem>
#include <fstream>

namespace {
namespace fs = std::filesystem;
struct Scenario {
    NetworkService service;
    std::string error;
    fs::path file = fs::temp_directory_path() /
        ("packet test " + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".txt");
    ~Scenario() {
        std::error_code ignored;
        fs::remove(file, ignored);
    }
    void setup() { REQUIRE(service.loadFile(SAMPLE_DIR "/sample_with_devices.txt", error)); }
    bool load(const std::string& text) {
        std::ofstream(file) << text;
        return service.loadPacketFile(file.u8string(), error);
    }
    void run() {
        for (int i = 0; i < 1000 && !service.simulationIdle(); ++i) service.step();
        REQUIRE(service.simulationIdle());
    }
};
}

TEST_CASE_FIXTURE(Scenario, "Scenario rows start together with independent intervals") {
    setup();
    REQUIRE(load("\xef\xbb\xbf# demo\n\nPC1 192.168.5.30 1 2 10000 255 # comment\n"
                 "Phone1 PC2 65535 1 0 16\n"));
    CHECK(service.stats().scheduled == 3);
    service.step();
    CHECK(service.stats().sent == 2);
    run();
    REQUIRE(service.delivered().size() == 3);
    CHECK(service.delivered().back().createdAtMs == 10000);
}

TEST_CASE_FIXTURE(Scenario, "Invalid rows never partially schedule or replace a batch") {
    setup();
    CHECK_FALSE(service.loadPacketFile(file.u8string(), error));
    CHECK_FALSE(load("# empty\n"));
    REQUIRE(service.sendPacket(0, 1) != NO_ID);
    for (auto row : {"R1 PC1 1 1 0 1", "PC1 missing 1 1 0 1", "PC1 192.168.1.10 1 1 0 1",
                     "PC1 PC2 0 1 0 1", "PC1 PC2 65536 1 0 1", "PC1 PC2 1 0 0 1",
                     "PC1 PC2 1 9999 0 1", "PC1 PC2 1 1 -1 1", "PC1 PC2 1 1 10001 1",
                     "PC1 PC2 1 1 0 0", "PC1 PC2 1 1 0 256", "PC1 PC2 1.5 1 0 1",
                     "PC1 PC2 1 1 0", "PC1 PC2 1 1 0 1 x", "\"PC1 PC2 1 1 0 1"}) {
        CAPTURE(row);
        CHECK_FALSE(load(std::string("PC1 PC2 1 1 0 1\n") + row));
        CHECK(error.find("Line 2:") == 0);
        CHECK(service.stats().scheduled == 1);
    }
    REQUIRE(load("PC1 PC2 1 9999 0 1"));
    CHECK(service.stats().active() == 10000);
}

TEST_CASE_FIXTURE(Scenario, "Save the last batch after playback and clear it on reset") {
    setup();
    CHECK_FALSE(service.savePacketFile(file.u8string(), error));
    REQUIRE(service.sendPackets({0, 1, 123, 3, 4, 5}) != NO_ID);
    REQUIRE(service.sendPacket(2, 3) != NO_ID);
    run();
    REQUIRE(service.savePacketFile(file.u8string(), error));
    service.resetSimulation();
    CHECK_FALSE(service.hasPacketBatch());
    REQUIRE(service.loadPacketFile(file.u8string(), error));
    CHECK(service.stats().scheduled == 4);
    service.step();
    service.sendPacket(1, 0);
    REQUIRE(service.savePacketFile(file.u8string(), error));
    service.resetSimulation();
    REQUIRE(service.loadPacketFile(file.u8string(), error));
    CHECK(service.stats().scheduled == 1);
    REQUIRE(service.loadFile(SAMPLE_DIR "/sample_disconnected.txt", error));
    CHECK_FALSE(service.hasPacketBatch());
}

TEST_CASE_FIXTURE(Scenario, "Quoted device names round trip and invalid saves preserve the file") {
    Network net;
    net.addRouter("R");
    net.addDevice("Desk #1", DeviceType::PC, 0);
    net.addDevice("Lab server", DeviceType::SERVER, 0);
    REQUIRE(savePackets(file.u8string(), net, {{0,1,42,3,7,9}}, error));
    CHECK_FALSE(savePackets(file.u8string(), net, {{0,2}}, error));
    std::vector<PacketRequest> rows;
    REQUIRE(loadPackets(file.u8string(), net, 3, rows, error));
    REQUIRE(rows.size() == 1);
    CHECK(rows[0].source == 0);
    CHECK(rows[0].destination == 1);
    CHECK(rows[0].sizeBytes == 42);
    CHECK(rows[0].count == 3);
    CHECK(rows[0].intervalMs == 7);
    CHECK(rows[0].ttl == 9);
}

TEST_CASE_FIXTURE(Scenario, "Sample traffic exercises delivery, queues, overflow and recovery") {
    setup();
    REQUIRE(service.loadPacketFile(SAMPLE_DIR "/packets_demo.txt", error));
    run();
    CHECK(service.stats().delivered == 11);
    service.resetSimulation();
    REQUIRE(service.loadPacketFile(SAMPLE_DIR "/packets_congestion.txt", error));
    service.step();
    CHECK(service.stats().queued > 0);
    run();
    CHECK(service.stats().delivered == 60);
    service.resetSimulation();
    REQUIRE(service.loadPacketFile(SAMPLE_DIR "/packets_overflow.txt", error));
    run();
    CHECK(service.stats().dropped == 49);
    REQUIRE(service.loadFile(SAMPLE_DIR "/sample_disconnected.txt", error));
    REQUIRE(service.loadPacketFile(SAMPLE_DIR "/packets_failure.txt", error));
    run();
    CHECK(service.stats().dropped == 3);
    CHECK(service.stats().delivered == 2);
    service.restoreLink(3);
    service.resetSimulation();
    REQUIRE(service.loadPacketFile(SAMPLE_DIR "/packets_failure.txt", error));
    run();
    CHECK(service.stats().delivered == 5);
}
