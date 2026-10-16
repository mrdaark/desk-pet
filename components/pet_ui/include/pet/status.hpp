#pragma once
#include "lvgl.h"
#include "pet/types.hpp"
namespace pet {
void status_init(lv_obj_t* screen);
void status_render(const Snapshot&);
}
