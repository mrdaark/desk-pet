#include "pet/status.hpp"
#include <algorithm>
#include <cstdio>
namespace pet {
namespace {
constexpr uint32_t muted=0x7183a5,online=0x6dddb2,accent=0xa6bcff;
lv_obj_t *battery,*wifi,*mqtt,*events,*battery_body,*battery_fill,*battery_text,*charge_h,*charge_v,*wifi_slash,*mqtt_slash,*count_text;
lv_obj_t* wifi_arcs[3];lv_obj_t* wifi_dot;lv_obj_t* mqtt_nodes[3];lv_obj_t* mqtt_line;
const lv_point_precise_t branches[]={{4,24},{16,4},{28,24}};
const lv_point_precise_t slash[]={{2,1},{30,29}};
void hidden(lv_obj_t* o,bool b){if(b)lv_obj_add_flag(o,LV_OBJ_FLAG_HIDDEN);else lv_obj_remove_flag(o,LV_OBJ_FLAG_HIDDEN);}
lv_obj_t* box(lv_obj_t* p,int x,int y,int w,int h){
 auto* o=lv_obj_create(p);lv_obj_remove_style_all(o);lv_obj_set_pos(o,x,y);lv_obj_set_size(o,w,h);
 lv_obj_remove_flag(o,LV_OBJ_FLAG_CLICKABLE);lv_obj_remove_flag(o,LV_OBJ_FLAG_SCROLLABLE);return o;
}
lv_obj_t* solid(lv_obj_t* p,int x,int y,int w,int h,uint32_t color,int radius=0){
 auto* o=box(p,x,y,w,h);lv_obj_set_style_bg_color(o,lv_color_hex(color),0);
 lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);lv_obj_set_style_radius(o,radius,0);return o;
}
lv_obj_t* text(lv_obj_t* p,int x,int y,int w){
 auto* o=lv_label_create(p);lv_obj_set_pos(o,x,y);lv_obj_set_width(o,w);
 lv_obj_set_style_text_font(o,&lv_font_montserrat_20,0);lv_obj_set_style_text_color(o,lv_color_hex(muted),0);
 lv_obj_remove_flag(o,LV_OBJ_FLAG_CLICKABLE);return o;
}
lv_obj_t* line(lv_obj_t* p,const lv_point_precise_t* points,unsigned count,uint32_t color){
 auto* o=lv_line_create(p);lv_line_set_points(o,points,count);
 lv_obj_set_style_line_width(o,2,0);lv_obj_set_style_line_color(o,lv_color_hex(color),0);
 lv_obj_remove_flag(o,LV_OBJ_FLAG_CLICKABLE);return o;
}
}
void status_init(lv_obj_t* screen){
 auto* row=box(screen,24,12,432,30);
 // Children are arranged from the right: battery (optional), Wi-Fi, MQTT, count.
 battery=box(row,0,0,104,30);wifi=box(row,0,0,32,30);mqtt=box(row,0,0,32,30);events=box(row,0,0,64,30);
 battery_body=box(battery,0,4,32,20);lv_obj_set_style_radius(battery_body,4,0);lv_obj_set_style_border_width(battery_body,2,0);
 solid(battery,32,10,3,8,muted,1);
 battery_fill=solid(battery,3,7,26,14,online,1);
 charge_h=solid(battery,12,13,10,2,0xd7e1fc,0);charge_v=solid(battery,16,9,2,10,0xd7e1fc,0);
 battery_text=text(battery,40,3,64);
 for(int i=0;i<3;i++){
  auto* arc=lv_arc_create(wifi);wifi_arcs[i]=arc;lv_obj_remove_style_all(arc);
  int size=32-i*10;lv_obj_set_size(arc,size,size);lv_obj_set_pos(arc,16-size/2,22-size/2);
  lv_arc_set_bg_angles(arc,225,315);lv_obj_set_style_arc_width(arc,3,LV_PART_MAIN);
  lv_obj_set_style_arc_opa(arc,LV_OPA_TRANSP,LV_PART_INDICATOR);lv_obj_set_style_bg_opa(arc,LV_OPA_TRANSP,LV_PART_KNOB);
  lv_obj_remove_flag(arc,LV_OBJ_FLAG_CLICKABLE);lv_obj_remove_flag(arc,LV_OBJ_FLAG_SCROLLABLE);
 }
 wifi_dot=solid(wifi,14,22,4,4,muted,2);wifi_slash=line(wifi,slash,2,0xd28e8e);
 mqtt_line=line(mqtt,branches,3,muted);
 mqtt_nodes[0]=solid(mqtt,12,0,8,8,muted,4);mqtt_nodes[1]=solid(mqtt,0,20,8,8,muted,4);mqtt_nodes[2]=solid(mqtt,24,20,8,8,muted,4);
 mqtt_slash=line(mqtt,slash,2,0xd28e8e);
 auto* bubble=box(events,0,4,24,19);lv_obj_set_style_radius(bubble,5,0);lv_obj_set_style_border_width(bubble,2,0);lv_obj_set_style_border_color(bubble,lv_color_hex(muted),0);
 solid(events,4,21,4,5,muted,1);
 for(int i=0;i<3;i++)solid(events,5+i*5,12,3,3,muted,1);
 count_text=text(events,32,3,32);
 hidden(battery,true);
}
void status_render(const Snapshot& s){
 int right=432;
 auto place=[&](lv_obj_t* o,int width){right-=width;lv_obj_set_x(o,right);right-=12;};
 hidden(battery,!s.battery.present);if(s.battery.present)place(battery,104);
 place(wifi,32);place(mqtt,32);place(events,64);
 uint32_t wifi_color=s.wifi?online:muted,mqtt_color=s.wifi&&s.mqtt?online:muted;
 for(auto* arc:wifi_arcs)lv_obj_set_style_arc_color(arc,lv_color_hex(wifi_color),LV_PART_MAIN);
 lv_obj_set_style_bg_color(wifi_dot,lv_color_hex(wifi_color),0);hidden(wifi_slash,s.wifi);
 for(auto* node:mqtt_nodes)lv_obj_set_style_bg_color(node,lv_color_hex(mqtt_color),0);
 lv_obj_set_style_line_color(mqtt_line,lv_color_hex(mqtt_color),0);hidden(mqtt_slash,s.wifi&&s.mqtt);
 if(s.battery.present){
  int percent=s.battery.percent;uint32_t color=percent<0?muted:percent<=15?0xff9a8c:online;
  if(s.battery.charging)color=0x6bdcff;
  lv_obj_set_style_border_color(battery_body,lv_color_hex(color),0);lv_obj_set_style_bg_color(battery_fill,lv_color_hex(color),0);
  lv_obj_set_width(battery_fill,std::max(1,std::clamp(percent,0,100)*26/100));hidden(battery_fill,percent<=0);
  hidden(charge_h,!s.battery.charging);hidden(charge_v,!s.battery.charging);
  char value[12];if(percent<0)std::snprintf(value,sizeof(value),"?");else std::snprintf(value,sizeof(value),"%d%%",percent);
  lv_label_set_text(battery_text,value);lv_obj_set_style_text_color(battery_text,lv_color_hex(color),0);
 }
 unsigned unread=0;for(const auto& notice:s.notices)if(notice.unread)++unread;
 char count[12];std::snprintf(count,sizeof(count),"%u",unread);lv_label_set_text(count_text,count);
 lv_obj_set_style_text_color(count_text,lv_color_hex(unread?accent:muted),0);
}
}
