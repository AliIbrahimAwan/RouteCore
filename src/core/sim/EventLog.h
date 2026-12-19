// Event log of the simulation (packet moved/dropped/delivered, tables recomputed); GUI can listen.
#pragma once
#include <functional>
#include <string>
#include <vector>

enum class EventType {
    PacketSent, PacketHop, PacketDelivered, PacketDroppedTtl, PacketDroppedNoRoute,
    PacketQueued, TransmissionStarted, PacketDroppedQueueFull, PacketDroppedLinkDown,
    LinkFailed, LinkRestored, RoutingRecomputed, Info
};

struct Event {
    double timeMs = 0;
    int tick = 0;
    EventType type = EventType::Info;
    std::string text;            // human-readable line for the console
};

class EventLog {
public:
    void add(int tick, EventType type, const std::string& text, double timeMs = 0);
    const std::vector<Event>& all() const;
    void clear();
    void setListener(std::function<void(const Event&)> fn);   // GUI hooks in here

private:
    std::vector<Event> events_;
    std::function<void(const Event&)> listener_;
};
