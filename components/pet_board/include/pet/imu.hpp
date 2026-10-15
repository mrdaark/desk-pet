#pragma once
#include "pet/orientation.hpp"
namespace pet {
bool imu_init();
bool imu_read(Accel& sample);
}
