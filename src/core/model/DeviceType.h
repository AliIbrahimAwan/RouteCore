// Enum of end-device kinds: PC, MOBILE, SERVER (+ string conversion, defined in Device.cpp).
#pragma once
#include <string>

enum class DeviceType { PC, MOBILE, SERVER };

const char* toString(DeviceType t);                              // "PC", "MOBILE", "SERVER"
bool parseDeviceType(const std::string& s, DeviceType& out);     // false if unknown text
