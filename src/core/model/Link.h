// Link between two ROUTERS: id, endpoints, cost, up/down. Devices are never part of a Link.
#pragma once

struct Link {
    int id = -1;
    int a = -1;       // router id
    int b = -1;       // router id
    double cost = 1;
    bool up = true;
};
