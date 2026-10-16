#pragma once
#include "lvgl.h"
#include "pet/types.hpp"
namespace pet {
void robot_init(lv_obj_t* parent);
void robot_render(Mood,Millis,bool attention=false,Millis attention_elapsed=0,bool expanded=false);
}
