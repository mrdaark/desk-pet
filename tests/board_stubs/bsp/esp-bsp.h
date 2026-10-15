#pragma once
#include <cstdint>
#include "lvgl.h"
lv_display_t* bsp_display_start();
lv_indev_t* bsp_display_get_input_dev();
bool bsp_display_lock(uint32_t timeout_ms);
void bsp_display_unlock();

#include "driver/i2c_master.h"
i2c_master_bus_handle_t bsp_i2c_get_handle();
