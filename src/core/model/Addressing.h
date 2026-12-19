#pragma once
#include <string>
#include <charconv>
#include <string_view>

namespace addressing {
// Each LAN gateway owns .1 and its devices share the same /24.
inline std::string lanPrefix(const std::string& gateway) {
    return gateway.substr(0, gateway.rfind('.') + 1);
}

inline bool validOctet(std::string_view text, int minimum, int maximum) {
    if (text.empty() || text.front() == '-' || (text.size() > 1 && text.front() == '0')) return false;
    int number = 0;
    const auto end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, number);
    return result.ec == std::errc{} && result.ptr == end && number >= minimum && number <= maximum;
}

inline bool validGateway(std::string_view ip) {
    constexpr std::string_view prefix = "192.168.";
    if (ip.size() <= prefix.size() + 2 || ip.substr(0, prefix.size()) != prefix ||
        ip.substr(ip.size() - 2) != ".1") return false;
    return validOctet(ip.substr(prefix.size(), ip.size() - prefix.size() - 2), 0, 255);
}

inline bool validDevice(std::string_view ip, const std::string& gateway) {
    const auto prefix = lanPrefix(gateway);
    return ip.substr(0, prefix.size()) == prefix && validOctet(ip.substr(prefix.size()), 2, 254);
}

struct Transit {
    std::string network;
    std::string first;
    std::string second;
};

// The link ID stays stable through edits and failures. Four addresses per /30 in 10/8.
constexpr int transitCapacity = 1 << 22;

inline Transit transit(int id) {
    const auto prefix = "10." + std::to_string(id / 16384) + "." +
                        std::to_string((id / 64) % 256) + ".";
    const int base = (id % 64) * 4;
    return {prefix + std::to_string(base) + "/30", prefix + std::to_string(base + 1),
            prefix + std::to_string(base + 2)};
}

inline std::string interfaceName(int id) { return "WAN" + std::to_string(id + 1); }
}
