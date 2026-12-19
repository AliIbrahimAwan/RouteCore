#pragma once
#include <string>

namespace addressing {
// Each LAN gateway owns .1 and its devices share the same /24.
inline std::string lanPrefix(const std::string& gateway) {
    return gateway.substr(0, gateway.rfind('.') + 1);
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
