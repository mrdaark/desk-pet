#include "pet/board.hpp"
#include "bsp/esp-bsp.h"
#include "bsp/display.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "esp_lv_adapter.h"
namespace pet {
static uint8_t brightness=65; static bool sleeping=false;
bool board_init(){
 gpio_config_t cfg={}; cfg.pin_bit_mask=1ULL<<18; cfg.mode=GPIO_MODE_INPUT;cfg.pull_up_en=GPIO_PULLUP_ENABLE;
 if(gpio_config(&cfg)!=ESP_OK)return false;
 if(!bsp_display_start())return false;
 return bsp_display_brightness_set(brightness)==ESP_OK;
}
bool board_button_pressed(){return gpio_get_level(GPIO_NUM_18)==0;}
void board_set_brightness(uint8_t p){if(p>100)p=100;if(p!=brightness){brightness=p;if(!sleeping)ESP_ERROR_CHECK_WITHOUT_ABORT(bsp_display_brightness_set(p));}}
void board_set_display_sleep(bool s){if(s!=sleeping){sleeping=s;ESP_ERROR_CHECK_WITHOUT_ABORT(bsp_display_brightness_set(s?0:brightness));}}
Millis board_now(){return esp_timer_get_time()/1000;}
// esp_lvgl_adapter uses -1 for an indefinite wait; 0 is a nonblocking try.
// BSP 2.0.1 also exposes an esp_err_t result through a bool wrapper, so use
// the adapter directly and never allow UI creation after a failed lock.
void board_ui_lock(){ESP_ERROR_CHECK(esp_lv_adapter_lock(-1));}
void board_ui_unlock(){esp_lv_adapter_unlock();}
}
