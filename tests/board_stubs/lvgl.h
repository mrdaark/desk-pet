#pragma once
#include <cstdint>
struct lv_display_t{};struct lv_obj_t{};struct lv_indev_t;
struct lv_point_t{int32_t x,y;};
constexpr int LV_INDEV_STATE_RELEASED=0,LV_INDEV_STATE_PRESSED=1;
struct lv_indev_data_t{lv_point_t point;int state;};
using lv_indev_read_cb_t=void(*)(lv_indev_t*,lv_indev_data_t*);
struct lv_indev_t{lv_indev_read_cb_t read_cb;int state=0;};
lv_indev_read_cb_t lv_indev_get_read_cb(lv_indev_t*);
void lv_indev_set_read_cb(lv_indev_t*,lv_indev_read_cb_t);
int lv_indev_get_state(lv_indev_t*);
void lv_indev_reset(lv_indev_t*,lv_obj_t*);
void lv_indev_wait_release(lv_indev_t*);
lv_obj_t* lv_screen_active();
void lv_obj_invalidate(lv_obj_t*);
