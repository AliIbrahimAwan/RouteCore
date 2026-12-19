#include <doctest/doctest.h>
#include "model/Network.h"

TEST_CASE("Device type tokens round trip and unknown input preserves the result") {
    DeviceType parsed = DeviceType::PC;
    for (auto type : {DeviceType::PC, DeviceType::MOBILE, DeviceType::SERVER}) {
        REQUIRE(parseDeviceType(toString(type), parsed));
        CHECK_UNARY(parsed == type);
    }
    CHECK_FALSE(parseDeviceType("SWITCH", parsed));
    CHECK_UNARY(parsed == DeviceType::SERVER);
}

TEST_CASE("Moving a device renews its lease and releases its old address") {
    Network network;
    const int a = network.addRouter("R1");
    const int b = network.addRouter("R2");
    REQUIRE(network.addDevice("PC", DeviceType::PC, a) == 0);
    REQUIRE(network.addDevice("Server", DeviceType::SERVER, b) == 1);
    CHECK(network.device(0).ip == "192.168.1.10");
    CHECK_FALSE(network.changeGateway(0, 99));
    REQUIRE(network.changeGateway(0, b));
    CHECK(network.device(0).gatewayRouter == b);
    CHECK(network.device(0).ip == "192.168.2.11");
    NodeRef ref;
    CHECK_FALSE(network.findByIp("192.168.1.10", ref));
    REQUIRE(network.findByIp("192.168.2.11", ref));
    CHECK(ref.kind == NodeKind::Device);
    CHECK(ref.id == 0);
    CHECK(network.changeGateway(0, b));
    CHECK(network.device(0).ip == "192.168.2.11");
    REQUIRE(network.addDevice("Mobile", DeviceType::MOBILE, a) == 2);
    CHECK(network.device(2).ip == "192.168.1.10");
    CHECK(network.graph().nodeCount() == 2);
}

TEST_CASE("Exhausted LAN refuses additions and preserves a device trying to move") {
    Network network;
    network.addRouter("A");
    network.addRouter("B");
    REQUIRE(network.addDevice("Mobile", DeviceType::MOBILE, 0) == 0);
    for (int n = 1; n <= 245; ++n)
        REQUIRE(network.addDevice("PC" + std::to_string(n), DeviceType::PC, 1) == n);
    CHECK(network.device(245).ip == "192.168.2.254");
    CHECK(network.addDevice("extra", DeviceType::PC, 1) == NO_ID);
    CHECK_FALSE(network.changeGateway(0, 1));
    CHECK(network.device(0).gatewayRouter == 0);
    NodeRef ref;
    REQUIRE(network.findByIp("192.168.1.10", ref));
    CHECK(ref.id == 0);
    CHECK(network.deviceCount() == 246);
}
