#pragma once
#include "pet/types.hpp"
namespace pet {
bool board_init(); bool board_button_pressed();
void board_set_brightness(uint8_t percent); void board_set_display_sleep(bool sleep);
Millis board_now(); void board_ui_lock(); void board_ui_unlock();
}
