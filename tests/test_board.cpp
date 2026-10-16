#include "pet/board.hpp"
#include "pet/imu.hpp"
#include "pet/power.hpp"
#include "lvgl.h"
#include "bsp/display.h"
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
static lv_display_t display;static lv_obj_t screen;static int panel_index=-1,invalidations=0;
static pet::Accel sample{1,0,0};
static void original_read(lv_indev_t*,lv_indev_data_t* data){data->point={10,20};data->state=LV_INDEV_STATE_PRESSED;}
static lv_indev_t input{original_read};
lv_display_t* bsp_display_start(){return &display;}
lv_indev_t* bsp_display_get_input_dev(){return &input;}
lv_indev_read_cb_t lv_indev_get_read_cb(lv_indev_t*i){return i->read_cb;}
void lv_indev_set_read_cb(lv_indev_t*i,lv_indev_read_cb_t cb){i->read_cb=cb;}
int lv_indev_get_state(lv_indev_t*i){return i->state;}
void lv_indev_reset(lv_indev_t*,lv_obj_t*){}
void lv_indev_wait_release(lv_indev_t*){}
lv_obj_t* lv_screen_active(){return &screen;}
void lv_obj_invalidate(lv_obj_t*){++invalidations;}
esp_err_t bsp_display_rotation_set(bsp_display_rotation_t r){panel_index=r;return ESP_OK;}
bool pet::imu_init(){return true;}
bool pet::imu_read(pet::Accel& a){a=sample;return true;}

esp_err_t bsp_display_brightness_set(int){return ESP_OK;}
static uint64_t configured=0;static int levels[19]={};
esp_err_t gpio_config(const gpio_config_t*c){configured|=c->pin_bit_mask;if(c->pin_bit_mask==(1ULL<<16))assert(c->pull_up_en==0);return ESP_OK;}
int gpio_get_level(int pin){return levels[pin];}
bool pet::power_init(){return true;}
bool pet::power_off(){return true;}
int64_t esp_timer_get_time(){return 0;}
int main(){
 pet::board_ui_lock();
 assert(calls==1&&wait_ms==-1);
 pet::board_ui_unlock();assert(unlocks==1);
 result=1;bool stopped=false;
 try{pet::board_ui_lock();}catch(const std::runtime_error&){stopped=true;}
 assert(stopped);assert(unlocks==1);
 result=ESP_OK;assert(pet::board_init());
 assert((configured&((1ULL<<0)|(1ULL<<16)|(1ULL<<18)))==((1ULL<<0)|(1ULL<<16)|(1ULL<<18)));
 levels[0]=levels[18]=1;levels[16]=0;
 for(auto key:{pet::ButtonId::User,pet::ButtonId::Boot,pet::ButtonId::Power})assert(!pet::board_button_pressed(key));
 levels[0]=0;assert(pet::board_button_pressed(pet::ButtonId::Boot));
 assert(!pet::board_button_pressed(pet::ButtonId::User));
 levels[18]=0;assert(pet::board_button_pressed(pet::ButtonId::User));
 levels[16]=1;assert(pet::board_button_pressed(pet::ButtonId::Power));
 for(unsigned n=0;n<=500;n+=100)pet::board_poll_orientation(n);
 assert(panel_index==0&&invalidations==1);
 lv_indev_data_t data{};input.read_cb(&input,&data);
 assert(data.point.x==20&&data.point.y==469);
 sample={0,-1,0};input.state=LV_INDEV_STATE_PRESSED;
 for(unsigned n=600;n<=1200;n+=100)pet::board_poll_orientation(n);
 assert(panel_index==0);input.state=LV_INDEV_STATE_RELEASED;
 for(unsigned n=1300;n<=1800;n+=100)pet::board_poll_orientation(n);
 assert(panel_index==1&&invalidations==2);
 input.read_cb(&input,&data);assert(data.point.x==469&&data.point.y==459);
 std::cout<<"board: indefinite adapter lock and failure check passed\n";
}
