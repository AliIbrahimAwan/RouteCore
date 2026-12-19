#include "Device.h"

const char* toString(DeviceType type) {
    switch (type) {
        case DeviceType::PC: return "PC";
        case DeviceType::MOBILE: return "MOBILE";
        case DeviceType::SERVER: return "SERVER";
    }
    return "UNKNOWN";
}

bool parseDeviceType(const std::string& text, DeviceType& out) {
    for (auto type : {DeviceType::PC, DeviceType::MOBILE, DeviceType::SERVER}) {
        if (text == toString(type)) {
            out = type;
            return true;
        }
    }
    return false;
}
