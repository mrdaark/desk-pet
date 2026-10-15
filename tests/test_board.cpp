#include "pet/board.hpp"
#include "esp_lv_adapter.h"
#include "driver/gpio.h"
#include <cassert>
#include <iostream>
static int calls=0,wait_ms=99,unlocks=0,result=ESP_OK;
esp_err_t esp_lv_adapter_lock(int32_t timeout){++calls;wait_ms=timeout;return result;}
void esp_lv_adapter_unlock(){++unlocks;}
// BSP 2.0.1 forwards an esp_err_t as bool; do not rely on that wrapper.
bool bsp_display_lock(uint32_t){return false;}
void bsp_display_unlock(){}
void* bsp_display_start(){return reinterpret_cast<void*>(1);}
esp_err_t bsp_display_brightness_set(int){return ESP_OK;}
esp_err_t gpio_config(const gpio_config_t*){return ESP_OK;}
int gpio_get_level(int){return 1;}
int64_t esp_timer_get_time(){return 0;}
int main(){
 pet::board_ui_lock();
 assert(calls==1&&wait_ms==-1);
 pet::board_ui_unlock();assert(unlocks==1);
 result=1;bool stopped=false;
 try{pet::board_ui_lock();}catch(const std::runtime_error&){stopped=true;}
 assert(stopped);assert(unlocks==1);
 std::cout<<"board: indefinite adapter lock and failure check passed\n";
}
