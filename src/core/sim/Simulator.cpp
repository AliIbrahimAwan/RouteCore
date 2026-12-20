#include "Simulator.h"
#include "algo/Sorting.h"
#include <utility>
#include <algorithm>

namespace {
constexpr std::int64_t psPerMs = 1000000000;
constexpr auto propagation = LinkSettings::propagationMs * psPerMs;

double milliseconds(std::int64_t time) {
    return static_cast<double>(time) / psPerMs;
}
}

Simulator::Simulator(Network& net, EventLog& log) : net_(net), log_(log) {}

int Simulator::sendPacket(int src, int dst) {
    return sendPackets({src, dst});
}

int Simulator::sendPackets(const PacketRequest& request) {
    if (request.validationError(net_.deviceCount(), SimulationStats::maxActive - stats_.active()))
        return NO_ID;

    if (batchTick_ != tick_) {
        batch_.clear();
        batchTick_ = tick_;
    }
    batch_.push_back(request);
    if (idle()) net_.recomputeRoutingTables();
    const auto& src = net_.device(request.source);
    const auto& dst = net_.device(request.destination);
    const int first = nextPacketId_;
    for (int i = 0; i < request.count; ++i) {
        Packet packet;
        packet.id = nextPacketId_++;
        packet.srcDevice = src.id;
        packet.dstDevice = dst.id;
        packet.srcIp = src.ip;
        packet.dstIp = dst.ip;
        packet.sizeBytes = request.sizeBytes;
        packet.ttl = request.ttl;
        schedule(now_ + psPerMs * request.intervalMs * i, Phase::Inject, std::move(packet));
    }
    stats_.scheduled += request.count;
    return first;
}

void Simulator::schedule(Time time, Phase phase, Packet packet, int link, int next) {
    const Key key{time, phase, packet.id};
    int slot = static_cast<int>(slots_.size());
    if (freeSlots_.empty()) {
        slots_.push_back({std::move(packet), link, next, phase, now_, time});
    } else {
        slot = freeSlots_.back();
        freeSlots_.pop_back();
        slots_[slot] = {std::move(packet), link, next, phase, now_, time};
    }
    events_.push(slot, key);
}

double Simulator::nextDelayMs() const {
    if (events_.empty()) return 0;
    return milliseconds(std::get<0>(events_.topKey()) - now_);
}

std::vector<PacketMotion> Simulator::motions() const {
    std::vector<PacketMotion> result;
    if (events_.empty()) return result;
    const auto next = std::get<0>(events_.topKey());
    for (int i = 0; i < static_cast<int>(slots_.size()); ++i) {
        const auto& event = slots_[i];
        if (!events_.contains(i) || event.phase == Phase::Inject) continue;
        const bool sending = event.phase == Phase::Finish;
        // Encode serialization in [0, 0.25] and propagation in [0.25, 1].
        auto progress = [&](Time at) {
            const double fraction = double(at - event.start) / (event.end - event.start);
            return sending ? 0.25 * fraction : 0.25 + 0.75 * fraction;
        };
        result.push_back({event.packet.path.back(), event.nextHop, progress(now_),
                          progress(next), sending, event.packet.id, event.packet.sizeBytes});
    }
    // Group by directed link, from the newest packet to the furthest along.
    mergeSort(result, [](const PacketMotion& a, const PacketMotion& b) {
        return std::tie(a.from, a.to, a.start, a.end) < std::tie(b.from, b.to, b.start, b.end);
    });
    return result;
}

void Simulator::record(const Packet& packet, EventType type, const std::string& message) {
    log_.add(tick_, type, "Packet " + std::to_string(packet.id) + " " + message, stats_.timeMs);
}

void Simulator::drop(const Packet& packet, EventType reason, const std::string& message) {
    switch (reason) {
    case EventType::PacketDroppedTtl: ++stats_.ttlDrops; break;
    case EventType::PacketDroppedNoRoute: ++stats_.noRouteDrops; break;
    case EventType::PacketDroppedQueueFull: ++stats_.queueDrops; break;
    case EventType::PacketDroppedLinkDown: ++stats_.linkDrops; break;
    default: break;
    }
    ++stats_.dropped;
    record(packet, reason, "dropped: " + message);
}

void Simulator::forward(Packet packet) {
    auto& router = net_.router(packet.path.back());
    const int destination = net_.device(packet.dstDevice).gatewayRouter;
    if (router.id == destination) {
        packet.deliveredAtMs = stats_.timeMs;
        const double delay = packet.deliveredAtMs - packet.createdAtMs;
        stats_.minDelayMs = stats_.delivered ? std::min(stats_.minDelayMs, delay) : delay;
        stats_.maxDelayMs = std::max(stats_.maxDelayMs, delay);
        stats_.totalDelayMs += delay;
        stats_.totalQueueMs += packet.queueDelayMs;
        stats_.totalTransmissionMs += packet.transmissionDelayMs;
        stats_.totalPropagationMs += packet.propagationDelayMs;
        stats_.deliveredBytes += packet.sizeBytes;
        stats_.deliveredHops += packet.path.size() - 1;
        ++stats_.delivered;
        record(packet, EventType::PacketDelivered, "delivered to " + packet.dstIp);
        delivered_.push_back(std::move(packet));
        return;
    }
    if (packet.ttl == 0) {
        drop(packet, EventType::PacketDroppedTtl, "TTL expired at " + router.name);
        return;
    }

    RouteEntry route;
    if (router.table.lookup(destination, route)) {
        for (auto& queue : router.outgoing) {
            const auto& link = net_.graph().link(queue.linkId);
            if (!link.up || (link.a != route.nextHop && link.b != route.nextHop)) continue;
            if (!queue.transmitting) {
                transmit(std::move(packet), queue, route.nextHop);
            } else if (queue.packets.size() >= router.queueCapacity) {
                drop(packet, EventType::PacketDroppedQueueFull, "queue full at " + router.name);
            } else {
                packet.queuedAtMs = stats_.timeMs;
                queue.packets.enqueue(packet);
                ++stats_.queued;
                stats_.peakQueued = std::max(stats_.peakQueued, stats_.queued);
                record(packet, EventType::PacketQueued, "queued at " + router.name);
            }
            return;
        }
    }
    drop(packet, EventType::PacketDroppedNoRoute, "no route from " + router.name);
}

void Simulator::transmit(Packet packet, OutgoingQueue& queue, int next) {
    const auto& link = net_.graph().link(queue.linkId);
    const int mbps = link.settings.value_or(LinkSettings{}).bandwidthMbps;
    // At 1 Mbps each bit takes one microsecond. Round to the nearest picosecond.
    const Time duration = (packet.sizeBytes * 8000000LL + mbps / 2) / mbps;
    packet.transmissionDelayMs += milliseconds(duration);
    --packet.ttl;
    queue.transmitting = true;
    ++stats_.transmitting;
    record(packet, EventType::TransmissionStarted,
           net_.router(packet.path.back()).name + " -> " + net_.router(next).name);
    schedule(now_ + duration, Phase::Finish, std::move(packet), link.id, next);
}

void Simulator::finish(Pending event) {
    auto& router = net_.router(event.packet.path.back());
    --stats_.transmitting;
    if (net_.graph().link(event.linkId).up) {
        ++stats_.inTransit;
        schedule(now_ + propagation, Phase::Arrive, std::move(event.packet),
                 event.linkId, event.nextHop);
    } else {
        drop(event.packet, EventType::PacketDroppedLinkDown, "link down");
    }
    for (auto& queue : router.outgoing) {
        if (queue.linkId != event.linkId) continue;
        queue.transmitting = false;
        while (!queue.packets.empty()) {
            auto packet = queue.packets.dequeue();
            --stats_.queued;
            packet.queueDelayMs += stats_.timeMs - packet.queuedAtMs;
            if (net_.graph().link(event.linkId).up) {
                transmit(std::move(packet), queue, event.nextHop);
                break;
            }
            forward(std::move(packet));
        }
        break;
    }
}

void Simulator::step() {
    if (events_.empty()) return;
    ++tick_;
    now_ = std::get<0>(events_.topKey());
    stats_.timeMs = milliseconds(now_);
    while (!events_.empty() && std::get<0>(events_.topKey()) == now_) {
        const auto phase = std::get<1>(events_.topKey());
        const int slot = events_.pop();
        Pending event = std::move(slots_[slot]);
        freeSlots_.push_back(slot);
        auto& packet = event.packet;
        if (phase == Phase::Finish) {
            finish(std::move(event));
            continue;
        }
        if (phase == Phase::Inject) {
            --stats_.scheduled;
            ++stats_.sent;
            stats_.sentBytes += packet.sizeBytes;
            packet.createdAtMs = stats_.timeMs;
            packet.path.push_back(net_.device(packet.srcDevice).gatewayRouter);
            record(packet, EventType::PacketSent, "sent from " + packet.srcIp);
        } else {
            --stats_.inTransit;
            if (!net_.graph().link(event.linkId).up) {
                drop(packet, EventType::PacketDroppedLinkDown, "link down");
                continue;
            }
            packet.propagationDelayMs += LinkSettings::propagationMs;
            packet.path.push_back(event.nextHop);
            record(packet, EventType::PacketHop, "arrived at " + net_.router(event.nextHop).name);
        }
        forward(std::move(packet));
    }
}

ReachabilityReport Simulator::setLinkUp(int linkId, bool up) {
    FailureManager failures(net_, log_);
    auto report = failures.setLinkUp(linkId, up, tick_, stats_.timeMs);
    if (!report.changed || up || idle()) return report;
    const auto& link = net_.graph().link(linkId);

    // Cancel both directions, including propagation, even if restored before the next step.
    MinHeap<Key> remaining(SimulationStats::maxActive);
    while (!events_.empty()) {
        const auto key = events_.topKey();
        const int slot = events_.pop();
        if (slots_[slot].linkId != linkId) {
            remaining.push(slot, key);
            continue;
        }
        if (std::get<1>(key) == Phase::Finish) --stats_.transmitting;
        else --stats_.inTransit;
        drop(slots_[slot].packet, EventType::PacketDroppedLinkDown, "link down");
        freeSlots_.push_back(slot);
    }
    events_ = std::move(remaining);
    for (int endpoint : {link.a, link.b}) {
        for (auto& queue : net_.router(endpoint).outgoing) {
            if (queue.linkId != linkId) continue;
            queue.transmitting = false;
            while (!queue.packets.empty()) {
                --stats_.queued;
                auto packet = queue.packets.dequeue();
                packet.queueDelayMs += stats_.timeMs - packet.queuedAtMs;
                forward(std::move(packet));
            }
        }
    }
    return report;
}

void Simulator::reset() {
    for (int i = 0; i < net_.routerCount(); ++i) {
        net_.router(i).inbox.clear();
        for (auto& queue : net_.router(i).outgoing) {
            queue.packets.clear();
            queue.transmitting = false;
        }
    }
    batch_.clear();
    slots_.clear();
    freeSlots_.clear();
    events_ = MinHeap<Key>(SimulationStats::maxActive);
    delivered_.clear();
    stats_ = {};
    now_ = 0;
    tick_ = 0;
    nextPacketId_ = 0;
    log_.clear();
}
