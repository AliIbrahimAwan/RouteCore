#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>
#include <QApplication>
#include <QLabel>
#include "StatisticsPanel.h"
#include "NetworkService.h"

int main(int argc, char** argv) {
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication app(argc, argv);
    return doctest::Context().run();
}

TEST_CASE("Statistics panel shows live queue, completed traffic and reset state") {
    StatisticsPanel panel;
    auto text = [&](const char* name) {
        auto label = panel.findChild<QLabel*>(name);
        REQUIRE(label != nullptr);
        return label->text();
    };
    Network network;
    network.addRouter("A");
    network.addRouter("B");
    network.addDevice("X", DeviceType::PC, 0);
    network.addDevice("Y", DeviceType::PC, 1);
    network.addLink(0, 1, {100, 100});
    network.router(0).setQueueCapacity(1);
    EventLog log;
    Simulator sim(network, log);
    sim.sendPackets({0, 1, 1500, 3});
    sim.step();
    panel.setStats(sim.stats());
    CHECK(text("trafficStats").contains("Queued: 1"));
    CHECK(text("dropStats").contains("Queue full: 1"));
    CHECK(text("delayStats").contains("No deliveries"));
    while (!sim.idle()) sim.step();
    panel.setStats(sim.stats());
    CHECK(text("rateStats").contains("66.67%"));
    CHECK(text("rateStats").contains("33.33%"));
    CHECK(text("delayStats").contains("5.180000 ms"));
    CHECK(text("trafficStats").contains("3000 bytes"));
    sim.reset();
    panel.setStats(sim.stats());
    CHECK(text("dropStats").contains("Queue full: 0"));
    CHECK(text("delayStats").contains("No deliveries"));
}
