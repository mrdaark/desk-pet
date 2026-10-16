#pragma once
#include <cstdint>
#include <vector>
#include <memory>
#include <string>
struct lv_font_t {};
inline const lv_font_t lv_font_montserrat_20{};
struct lv_point_precise_t {int x,y;};
struct lv_image_header_t {uint32_t magic=0,cf=0,flags=0,w=0,h=0,stride=0;};
struct lv_image_dsc_t {lv_image_header_t header;uint32_t data_size=0;const uint8_t* data=nullptr;};
struct lv_obj_t {int x=0,y=0,w=0,h=0,scale_x=256,scale_y=256;unsigned flags=3,scale=256;std::string text;const lv_image_dsc_t* source=nullptr;std::vector<lv_obj_t*> children;};
inline std::vector<std::unique_ptr<lv_obj_t>> objects;
constexpr unsigned LV_OBJ_FLAG_CLICKABLE=1,LV_OBJ_FLAG_SCROLLABLE=2,LV_OBJ_FLAG_HIDDEN=4;
constexpr unsigned LV_OPA_COVER=255,LV_OPA_30=77,LV_IMAGE_HEADER_MAGIC=9,LV_COLOR_FORMAT_ARGB8888=16;
constexpr unsigned LV_OPA_TRANSP=0,LV_PART_MAIN=0,LV_PART_INDICATOR=1,LV_PART_KNOB=2;
inline lv_obj_t* lv_obj_create(lv_obj_t* p){objects.push_back(std::make_unique<lv_obj_t>());auto* o=objects.back().get();if(p)p->children.push_back(o);return o;}
inline lv_obj_t* lv_image_create(lv_obj_t* p){return lv_obj_create(p);}
inline lv_obj_t* lv_label_create(lv_obj_t* p){return lv_obj_create(p);}
inline lv_obj_t* lv_arc_create(lv_obj_t* p){return lv_obj_create(p);}
inline lv_obj_t* lv_line_create(lv_obj_t* p){return lv_obj_create(p);}
inline void lv_label_set_text(lv_obj_t* o,const char* text){o->text=text;}
inline void lv_obj_set_width(lv_obj_t* o,int width){o->w=width;}
inline void lv_obj_set_style_text_font(lv_obj_t*,const lv_font_t*,int){}
inline void lv_obj_set_style_text_color(lv_obj_t*,uint32_t,int){}
inline void lv_obj_set_style_line_width(lv_obj_t*,int,int){}
inline void lv_obj_set_style_line_color(lv_obj_t*,uint32_t,int){}
inline void lv_line_set_points(lv_obj_t*,const lv_point_precise_t*,unsigned){}
inline void lv_arc_set_bg_angles(lv_obj_t*,int,int){}
inline void lv_obj_set_style_arc_width(lv_obj_t*,int,int){}
inline void lv_obj_set_style_arc_color(lv_obj_t*,uint32_t,int){}
inline void lv_obj_set_style_arc_opa(lv_obj_t*,unsigned,int){}
inline void lv_obj_remove_style_all(lv_obj_t*){}
inline void lv_obj_set_pos(lv_obj_t* o,int x,int y){o->x=x;o->y=y;}
inline void lv_obj_set_x(lv_obj_t* o,int x){o->x=x;}
inline void lv_obj_set_y(lv_obj_t* o,int y){o->y=y;}
inline void lv_obj_set_size(lv_obj_t* o,int w,int h){o->w=w;o->h=h;}
inline void lv_obj_add_flag(lv_obj_t* o,unsigned f){o->flags|=f;}
inline void lv_obj_remove_flag(lv_obj_t* o,unsigned f){o->flags&=~f;}
inline uint32_t lv_color_hex(uint32_t c){return c;}
inline void lv_obj_set_style_bg_color(lv_obj_t*,uint32_t,int){}
inline void lv_obj_set_style_bg_opa(lv_obj_t*,unsigned,int){}
inline void lv_obj_set_style_radius(lv_obj_t*,int,int){}
inline void lv_obj_set_style_border_width(lv_obj_t*,int,int){}
inline void lv_obj_set_style_border_color(lv_obj_t*,uint32_t,int){}
inline void lv_obj_set_style_transform_rotation(lv_obj_t*,int,int){}
inline void lv_image_set_pivot(lv_obj_t*,int,int){}
inline void lv_image_set_scale(lv_obj_t* o,unsigned scale){o->scale=scale;}
inline void lv_obj_set_style_transform_scale_x(lv_obj_t* o,int n,int){o->scale_x=n;}
inline void lv_obj_set_style_transform_scale_y(lv_obj_t* o,int n,int){o->scale_y=n;}
inline void lv_obj_set_style_transform_pivot_x(lv_obj_t*,int,int){}
inline void lv_obj_set_style_transform_pivot_y(lv_obj_t*,int,int){}
inline void lv_image_set_antialias(lv_obj_t*,bool){}
inline void lv_image_set_src(lv_obj_t* o,const lv_image_dsc_t* s){o->source=s;}
