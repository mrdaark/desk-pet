#include "pet/board.hpp"
#include "bsp/esp-bsp.h"
#include "bsp/display.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "esp_lv_adapter.h"
#include "pet/imu.hpp"
#include "pet/power.hpp"
#include "pet/orientation.hpp"
#include "sdkconfig.h"
#include "lvgl.h"
namespace pet {
static uint8_t brightness=65; static bool sleeping=false;
static lv_indev_t* touch=nullptr;
static lv_indev_read_cb_t native_touch_read=nullptr;
static OrientationFilter orientation;
static Rotation rotation=Rotation::R0;
static bool auto_rotation=false,poll_started=false;
static Millis last_poll=0;
static void rotated_touch_read(lv_indev_t* input,lv_indev_data_t* data){
 native_touch_read(input,data);
 Point p=unrotate_point({static_cast<int>(data->point.x),static_cast<int>(data->point.y)},rotation);
 data->point.x=p.x;data->point.y=p.y;
}
bool board_init(){
 gpio_config_t cfg={}; cfg.pin_bit_mask=(1ULL<<18)|(1ULL<<0); cfg.mode=GPIO_MODE_INPUT;cfg.pull_up_en=GPIO_PULLUP_ENABLE;
 if(gpio_config(&cfg)!=ESP_OK)return false;
 // PWRON is inverted by BSS138: SYS_OUT/GPIO16 is high while pressed.
 // It has an external pull-up; leave internal pulls disabled.
 cfg={};cfg.pin_bit_mask=1ULL<<16;cfg.mode=GPIO_MODE_INPUT;
 if(gpio_config(&cfg)!=ESP_OK)return false;
 if(!bsp_display_start())return false;
 if(!power_init())ESP_LOGW("pet.board","AXP2101 unavailable: power-off control disabled");
 if(bsp_display_brightness_set(brightness)!=ESP_OK)return false;
 board_ui_lock();
 touch=bsp_display_get_input_dev();
 if(touch){native_touch_read=lv_indev_get_read_cb(touch);if(native_touch_read)lv_indev_set_read_cb(touch,rotated_touch_read);}
 board_ui_unlock();
 auto_rotation=touch&&native_touch_read&&imu_init();
 return true;
}
bool board_button_pressed(ButtonId key){
 switch(key){
 case ButtonId::Boot:return gpio_get_level(GPIO_NUM_0)==0;
 case ButtonId::Power:return gpio_get_level(GPIO_NUM_16)!=0;
 default:return gpio_get_level(GPIO_NUM_18)==0;
 }
}
void board_set_brightness(uint8_t p){if(p>100)p=100;if(p!=brightness){brightness=p;if(!sleeping)ESP_ERROR_CHECK_WITHOUT_ABORT(bsp_display_brightness_set(p));}}
void board_set_display_sleep(bool s){if(s!=sleeping){sleeping=s;ESP_ERROR_CHECK_WITHOUT_ABORT(bsp_display_brightness_set(s?0:brightness));}}
Millis board_now(){return esp_timer_get_time()/1000;}
// esp_lvgl_adapter uses -1 for an indefinite wait; 0 is a nonblocking try.
// BSP 2.0.1 also exposes an esp_err_t result through a bool wrapper, so use
// the adapter directly and never allow UI creation after a failed lock.
void board_ui_lock(){ESP_ERROR_CHECK(esp_lv_adapter_lock(-1));}
void board_ui_unlock(){esp_lv_adapter_unlock();}
// Called from the LVGL timer task, with the adapter lock already held.
// Keep LVGL/adapter software rotation at zero; the square CO5300 panel rotates
// in hardware and the callback above applies the inverse to native touch data.
void board_poll_orientation(Millis now){
 if(!auto_rotation)return;
 if(poll_started&&now-last_poll<100)return;
 poll_started=true;last_poll=now;
 if(lv_indev_get_state(touch)==LV_INDEV_STATE_PRESSED){orientation.cancel();return;}
 Accel sample{};
 if(!imu_read(sample)){orientation.cancel();return;}
 auto desired=orientation.update(sample.x,sample.y,sample.z,now);
 if(!desired)return;
 Rotation adjusted=static_cast<Rotation>((static_cast<unsigned>(*desired)+CONFIG_PET_ORIENTATION_OFFSET)%4);
 if(adjusted==rotation)return;
 auto panel=static_cast<bsp_display_rotation_t>(panel_rotation_index(adjusted));
 if(bsp_display_rotation_set(panel)!=ESP_OK){auto_rotation=false;ESP_LOGW("pet.board","Panel rotation failed; keeping last orientation");return;}
 rotation=adjusted;
 lv_indev_reset(touch,nullptr);lv_indev_wait_release(touch);
 lv_obj_invalidate(lv_screen_active());
 ESP_LOGI("pet.board","Rotation %u deg, accel %.2f %.2f %.2f",static_cast<unsigned>(rotation)*90,sample.x,sample.y,sample.z);
}
}
