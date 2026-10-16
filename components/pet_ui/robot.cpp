#include "pet/robot.hpp"
#include "pet/character_layout.hpp"
#include <cmath>
namespace pet {
namespace {
lv_obj_t *root,*body,*eye_l,*eye_r,*mouth,*arm_l,*arm_r,*keyboard,*antenna,*shine;
int applied_scale=0;
lv_obj_t* shape(lv_obj_t* p,int x,int y,int w,int h,uint32_t color,int radius){
 auto* o=lv_obj_create(p);lv_obj_remove_style_all(o);lv_obj_set_pos(o,x,y);lv_obj_set_size(o,w,h);
 lv_obj_set_style_bg_color(o,lv_color_hex(color),0);lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);lv_obj_set_style_radius(o,radius,0);
 lv_obj_remove_flag(o,LV_OBJ_FLAG_CLICKABLE);lv_obj_remove_flag(o,LV_OBJ_FLAG_SCROLLABLE);return o;
}
void show(lv_obj_t* o,bool visible){if(visible)lv_obj_remove_flag(o,LV_OBJ_FLAG_HIDDEN);else lv_obj_add_flag(o,LV_OBJ_FLAG_HIDDEN);}
}
void robot_init(lv_obj_t* p){
 root=p;applied_scale=0;
 lv_obj_set_style_transform_pivot_x(root,0,0);lv_obj_set_style_transform_pivot_y(root,0,0);
 shape(p,78,224,160,12,0x12182b,20);
 shape(p,106,195,35,30,0x485cbb,12);shape(p,175,195,35,30,0x485cbb,12);
 arm_l=shape(p,40,115,32,65,0x738bf1,16);arm_r=shape(p,244,115,32,65,0x738bf1,16);
 shape(p,150,23,14,30,0x6275c9,6);antenna=shape(p,141,9,32,25,0xa8c9ff,16);
 body=shape(p,68,51,180,158,0x8197ff,38);
 lv_obj_set_style_border_width(body,3,0);lv_obj_set_style_border_color(body,lv_color_hex(0xadbaff),0);
 shine=shape(body,23,10,74,6,0xb8c6ff,4);
 auto* face=shape(body,16,28,148,100,0x111e32,24);
 lv_obj_set_style_border_width(face,2,0);lv_obj_set_style_border_color(face,lv_color_hex(0x40589e),0);
 eye_l=shape(face,29,30,23,27,0xa5f5f1,9);eye_r=shape(face,96,30,23,27,0xa5f5f1,9);
 mouth=shape(face,66,68,19,5,0xa5f5f1,3);
 shape(body,78,138,24,5,0xd2ddff,3);
 keyboard=shape(p,72,192,172,34,0x313f66,10);
 for(int i=0;i<8;i++)shape(keyboard,11+i*19,11,12,5,0x849cc4,2);
 show(keyboard,false);
}
void robot_render(Mood m,Millis n,bool attention,Millis elapsed,bool expanded){
 auto layout=character_layout(expanded);
 if(applied_scale!=layout.scale){
  applied_scale=layout.scale;
  lv_obj_set_style_transform_scale_x(root,applied_scale,0);lv_obj_set_style_transform_scale_y(root,applied_scale,0);
 }
 bool working=m==Mood::Working, happy=m==Mood::Happy||m==Mood::Done,sleep=m==Mood::Sleep;
 int bob=int(std::sin(double(n)/800)*3);int drift=int(std::sin(double(n)/47000)*4);
 lv_obj_set_pos(root,layout.x+drift,attention?layout.y-int(std::abs(std::sin(double(elapsed)/150))*14):layout.y+bob);
 int look=(n/4000)%4==1?5:((n/4000)%4==3?-5:0);
 if(m==Mood::Waiting)look=int(std::sin(double(n)/450)*7);
 bool blink=!attention&&n%5200<130;int height=sleep||blink?4:(happy?10:27);
 lv_obj_set_pos(eye_l,29+look,happy?31:30+(27-height)/2);lv_obj_set_size(eye_l,23,height);
 lv_obj_set_pos(eye_r,96+look,happy?31:30+(27-height)/2);lv_obj_set_size(eye_r,23,height);
 lv_obj_set_style_transform_rotation(eye_l,m==Mood::Alert?140:(happy?-180:0),0);
 lv_obj_set_style_transform_rotation(eye_r,m==Mood::Alert?-140:(happy?180:0),0);
 uint32_t color=m==Mood::Alert?0xffbe8c:0xa5f5f1;
 lv_obj_set_style_bg_color(eye_l,lv_color_hex(color),0);lv_obj_set_style_bg_color(eye_r,lv_color_hex(color),0);
 lv_obj_set_size(mouth,happy?28:19,happy?10:5);lv_obj_set_x(mouth,happy?61:66);
 show(keyboard,working&&!attention);lv_obj_set_y(arm_l,working?145:115);
 lv_obj_set_y(arm_r,happy?80:working?145:115);
 if(working){lv_obj_set_y(arm_l,145+(n/140%2)*5);lv_obj_set_y(arm_r,150-(n/140%2)*5);}
 if(attention){lv_obj_set_y(arm_l,70+int(std::sin(double(elapsed)/90)*16));lv_obj_set_y(arm_r,70-int(std::sin(double(elapsed)/90)*16));}
 lv_obj_set_style_bg_color(antenna,lv_color_hex(m==Mood::Alert?0xffaa70:0xa8c9ff),0);
 lv_obj_set_style_bg_opa(shine,sleep?LV_OPA_30:LV_OPA_COVER,0);
}
}
