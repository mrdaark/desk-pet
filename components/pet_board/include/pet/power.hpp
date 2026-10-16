#pragma once
#include "pet/types.hpp"
namespace pet {
bool power_init();
bool power_off();
// Presence is authoritative; percent -1 means the gauge could not be read.
bool power_read_battery(BatteryStatus&);
}
