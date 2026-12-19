#include "Router.h"

bool Router::setQueueCapacity(int capacity) {
    if (capacity < 1 || capacity > 10000) return false;
    for (const auto& queue : outgoing)
        if (queue.packets.size() > capacity) return false;
    queueCapacity = capacity;
    return true;
}

bool Router::enqueueForLink(int linkId, const Packet& packet) {
    for (auto& queue : outgoing) {
        if (queue.linkId != linkId) continue;
        if (queue.packets.size() >= queueCapacity) return false;
        queue.packets.enqueue(packet);
        return true;
    }
    return false;
}
