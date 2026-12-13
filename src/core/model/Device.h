// End device (PC/mobile/server): leaf node attached to ONE gateway router; only sends and receives packets.
#pragma once
#include <string>
#include "model/DeviceType.h"
#include "model/Types.h"

struct Device {
    int id = NO_ID;
    std::string name;
    std::string ip;
    DeviceType type = DeviceType::PC;
    int gatewayRouter = NO_ID;   // router id this device is plugged into
    double x = 0, y = 0;         // canvas position (saved in topology files)
};
