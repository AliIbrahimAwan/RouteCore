// Router: id, name, IP, canvas position, incoming packet queue and routing table.
#pragma once
#include <string>
#include "ds/Queue.h"
#include "model/Packet.h"
#include "model/RoutingTable.h"
#include "model/Types.h"

struct OutgoingQueue {
    int linkId;
    Queue<Packet> packets;
    bool transmitting = false;
};

struct Router {
    int id = NO_ID;
    std::string name;
    std::string ip;
    double x = 0, y = 0;         // canvas position (saved in topology files)
    Queue<Packet> inbox;         // packets waiting to be forwarded
    RoutingTable table;
    int queueCapacity = 50;
    std::vector<OutgoingQueue> outgoing;

    bool setQueueCapacity(int capacity);
    bool enqueueForLink(int linkId, const Packet& packet);
};
