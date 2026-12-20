#include "PacketIO.h"
#include "TextFile.h"
#include <algorithm>

namespace {
int endpoint(const Network& net, const std::string& token) {
    NodeRef ref;
    if (net.findByIp(token, ref) && ref.kind == NodeKind::Device) return ref.id;
    int id = net.deviceByName(token);
    if (id == NO_ID) throw std::runtime_error("Unknown device: " + token);
    return id;
}
}

bool loadPackets(const std::string& path, const Network& net, int available,
                 std::vector<PacketRequest>& requests, std::string& error) {
    error.clear();
    std::ifstream input(std::filesystem::u8path(path), std::ios::binary);
    if (!input) {
        error = "Cannot open packet file";
        return false;
    }
    textfile::Reader reader(input);
    std::vector<PacketRequest> batch;
    available = std::min(available, SimulationStats::maxActive);
    try {
        using textfile::number;
        while (true) {
            auto row = reader.next(false);
            if (row.empty()) break;
            if (row.size() != 6)
                throw std::runtime_error("Expected source destination bytes count intervalMs TTL");
            PacketRequest r{endpoint(net, row[0]), endpoint(net, row[1]),
                            number<int>(row[2], "size"), number<int>(row[3], "count"),
                            number<int>(row[4], "interval"), number<int>(row[5], "TTL")};
            if (auto reason = r.validationError(net.deviceCount(), available))
                throw std::runtime_error(reason);
            available -= r.count;
            batch.push_back(r);
        }
        if (batch.empty()) throw std::runtime_error("No packet requests");
    } catch (const std::runtime_error& e) {
        error = "Line " + std::to_string(std::max(1, reader.line)) + ": " + e.what();
        return false;
    }
    requests = std::move(batch);
    return true;
}

bool savePackets(const std::string& path, const Network& net,
                 const std::vector<PacketRequest>& requests, std::string& error) {
    if (requests.empty()) {
        error = "Send or load a packet scenario first";
        return false;
    }
    int available = SimulationStats::maxActive;
    for (const auto& r : requests) {
        if (auto reason = r.validationError(net.deviceCount(), available)) {
            error = reason;
            return false;
        }
        available -= r.count;
    }
    auto label = [&](int id) -> const std::string& {
        const auto& d = net.device(id);
        return endpoint(net, d.name) == id ? d.name : d.ip;
    };
    return textfile::replaceFile(path, error, [&](std::ostream& out) {
        out.imbue(std::locale::classic());
        out << "# Source Destination Bytes Count IntervalMs TTL\n";
        for (const auto& r : requests)
            out << std::quoted(label(r.source)) << ' ' << std::quoted(label(r.destination))
                << ' ' << r.sizeBytes << ' ' << r.count << ' ' << r.intervalMs << ' ' << r.ttl << '\n';
    }, [&](const std::string& temp) {
        std::vector<PacketRequest> check;
        return loadPackets(temp, net, SimulationStats::maxActive, check, error);
    });
}
