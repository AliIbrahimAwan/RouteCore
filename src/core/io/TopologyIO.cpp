#include "TopologyIO.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace fs = std::filesystem;

namespace {
using Fields = std::vector<std::string>;

template <typename T>
T number(const std::string& token, const char* field) {
    std::istringstream input(token);
    input.imbue(std::locale::classic());
    T value;
    if (!(input >> value) || !input.eof() || !std::isfinite(value))
        throw std::runtime_error(std::string("Invalid ") + field + ": " + token);
    return value;
}

class Reader {
public:
    explicit Reader(std::istream& input) : input_(input) {}
    int line = 0;

    Fields next(bool required = true) {
        std::string text;
        while (std::getline(input_, text)) {
            ++line;
            if (line == 1 && text.compare(0, 3, "\xef\xbb\xbf") == 0) text.erase(0, 3);
            if (text.find('\0') != std::string::npos) throw std::runtime_error("Unexpected NUL byte");
            std::istringstream row(text);
            Fields fields;
            while (row >> std::ws && !row.eof() && row.peek() != '#') {
                std::string field;
                if (!(row >> std::quoted(field))) throw std::runtime_error("Invalid quoted value");
                fields.push_back(field);
            }
            if (!fields.empty()) return fields;
        }
        if (input_.bad()) throw std::runtime_error("Unable to read file");
        if (required) {
            ++line;
            throw std::runtime_error("Unexpected end of file");
        }
        return {};
    }

private:
    std::istream& input_;
};

int count(const Fields& fields, const std::string& section, int maximum) {
    if (fields.size() != 2 || fields[0] != section)
        throw std::runtime_error("Expected " + section + " and a count");
    const int n = number<int>(fields[1], "section count");
    if (n < 0 || n > maximum) throw std::runtime_error("Invalid " + section + " count");
    return n;
}

double coordinate(const std::string& token) {
    const auto value = number<double>(token, "coordinate");
    if (std::abs(value) > 1000000) throw std::runtime_error("Coordinate outside canvas range");
    return value;
}

void readLink(Fields fields, Network& net) {
    const bool down = fields.back() == "DOWN";
    if (down || fields.back() == "UP") fields.pop_back();
    if (fields.size() != 3 && fields.size() != 4)
        throw std::runtime_error("Expected two routers and a cost or distance and bandwidth");
    const int a = net.routerByName(fields[0]);
    const int b = net.routerByName(fields[1]);
    if (a == NO_ID || b == NO_ID) throw std::runtime_error("Unknown link endpoint");
    if (a == b) throw std::runtime_error("A link needs two different routers");
    int id;
    if (fields.size() == 3) {
        const double cost = number<double>(fields[2], "cost");
        if (cost <= 0 || cost >= INF_COST) throw std::runtime_error("Invalid link cost");
        id = net.addLink(a, b, cost);
    } else {
        LinkSettings settings{number<int>(fields[2], "distance"), number<int>(fields[3], "bandwidth")};
        if (!settings.valid()) throw std::runtime_error("Expected 1-100000 m and 1-10000 Mbps");
        id = net.addLink(a, b, settings);
    }
    if (id == NO_ID) throw std::runtime_error("Duplicate link");
    if (down) net.graph().setLinkUp(id, false);
}

void parse(Reader& reader, Network& net) {
    const int routers = count(reader.next(), "ROUTERS", 256);
    const int columns = std::max(1, static_cast<int>(std::ceil(std::sqrt(routers))));
    for (int i = 0; i < routers; ++i) {
        const auto row = reader.next();
        if (row.size() != 2 && row.size() != 4 && row.size() != 5)
            throw std::runtime_error("Expected name IP [x y [queue capacity]]");
        const double x = row.size() >= 4 ? coordinate(row[2]) : (i % columns) * 300;
        const double y = row.size() >= 4 ? coordinate(row[3]) : (i / columns) * 240;
        const int id = net.addRouter(row[0], row[1], x, y);
        if (id == NO_ID) throw std::runtime_error("Invalid or duplicate router name or LAN IP");
        if (row.size() == 5 && !net.router(id).setQueueCapacity(number<int>(row[4], "capacity")))
            throw std::runtime_error("Queue capacity must be 1-10000");
    }

    auto header = reader.next();
    if (header[0] == "DEVICES") {
        const int devices = count(header, "DEVICES", routers * 253);
        std::vector<int> offsets(routers);
        for (int i = 0; i < devices; ++i) {
            const auto row = reader.next();
            if (row.size() != 4 && row.size() != 6)
                throw std::runtime_error("Expected name IP type gateway [x y]");
            DeviceType type;
            if (!parseDeviceType(row[2], type)) throw std::runtime_error("Unknown device type");
            const int gateway = net.routerByName(row[3]);
            if (gateway == NO_ID) throw std::runtime_error("Unknown gateway: " + row[3]);
            const auto& router = net.router(gateway);
            const int offset = offsets[gateway]++;
            const double x = row.size() == 6 ? coordinate(row[4]) : std::clamp(router.x + (offset % 3 - 1) * 100, -1e6, 1e6);
            const double y = row.size() == 6 ? coordinate(row[5]) : std::clamp(router.y + 90 * (1 + offset / 3), -1e6, 1e6);
            if (net.addDevice(row[0], row[1], type, gateway, x, y) == NO_ID)
                throw std::runtime_error("Duplicate name/IP or invalid device address for " + row[3]);
        }
        header = reader.next();
    }

    const int links = count(header, "LINKS", routers * (routers - 1) / 2);
    for (int i = 0; i < links; ++i) readLink(reader.next(), net);
    if (!reader.next(false).empty()) throw std::runtime_error("Unexpected data after LINKS");
}

void serialize(std::ostream& out, const Network& net) {
    out.imbue(std::locale::classic());
    out << std::setprecision(std::numeric_limits<double>::max_digits10);
    out << "ROUTERS " << net.routerCount() << '\n';
    for (const auto& r : net.routers())
        out << std::quoted(r.name) << ' ' << r.ip << ' ' << r.x << ' ' << r.y << ' '
            << r.queueCapacity << '\n';
    out << "DEVICES " << net.deviceCount() << '\n';
    for (const auto& d : net.devices())
        out << std::quoted(d.name) << ' ' << d.ip << ' ' << toString(d.type) << ' '
            << std::quoted(net.router(d.gatewayRouter).name) << ' ' << d.x << ' ' << d.y << '\n';
    out << "LINKS " << net.graph().edgeCount() << '\n';
    for (const auto& link : net.graph().links()) {
        out << std::quoted(net.router(link.a).name) << ' ' << std::quoted(net.router(link.b).name) << ' ';
        if (link.settings) out << link.settings->distanceM << ' ' << link.settings->bandwidthMbps;
        else out << link.cost;
        out << (link.up ? " UP\n" : " DOWN\n");
    }
}

bool readFile(const std::string& path, Network& net, std::string& error) {
    error.clear();
    std::ifstream input(fs::u8path(path));
    if (!input) {
        error = "Cannot open topology file for reading";
        return false;
    }
    Reader reader(input);
    try {
        parse(reader, net);
    } catch (const std::runtime_error& e) {
        error = "Line " + std::to_string(reader.line) + ": " + e.what();
        return false;
    }
    return true;
}
} // namespace

bool loadTopology(const std::string& path, Network& net, std::string& error) {
    Network candidate;
    if (!readFile(path, candidate, error)) return false;
    candidate.recomputeRoutingTables();
    net = std::move(candidate);
    return true;
}

bool saveTopology(const std::string& path, const Network& net, std::string& error) {
    error.clear();
    const auto target = fs::u8path(path);
    if (target.filename().empty()) {
        error = "Missing topology filename";
        return false;
    }
    // Stage on the destination volume. A failed write or rename leaves the old file intact.
    const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto staging = target.parent_path() / (".router-" + std::to_string(nonce));
    std::error_code ec;
    if (!fs::create_directory(staging, ec)) {
        error = "Cannot create temporary file in destination folder";
        return false;
    }
    const auto temp = staging / "topology.txt";
    std::ofstream out(temp);
    if (out) serialize(out, net);
    out.close();
    if (!out) error = "Could not write topology";
    Network check;
    if (out && readFile(temp.u8string(), check, error)) {
        fs::rename(temp, target, ec);
        if (ec) error = "Cannot replace destination: " + ec.message();
    }
    fs::remove(temp, ec);
    fs::remove(staging, ec);
    return error.empty();
}
