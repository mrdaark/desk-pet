#include "pet/ui.hpp"
#include "pet/robot.hpp"
#include "pet/status.hpp"
#include "pet/character_layout.hpp"
#include "pet/display_text.hpp"
#include "lvgl.h"
#include <string>
#include <cstdio>
#include <cmath>
LV_FONT_DECLARE(pet_font)
namespace pet {
namespace {
void (*sink)(const UiAction&);
lv_obj_t *screen,*pet_page,*timer_page,*notice_page,*robot,*caption,*preview_title,*time_label,*timer_state,*toggle_label,*notice_list,*quiet_label,*bar,*attention_frame,*top_controls,*bottom_controls,*timer_controls,*notice_controls,*wake_surface,*light_overlay,*dim_label,*brightness_label;
Screen current=Screen::Pet;bool rendered=false,quiet=false;std::string notices_key;
void hidden(lv_obj_t* o,bool b){if(b)lv_obj_add_flag(o,LV_OBJ_FLAG_HIDDEN);else lv_obj_remove_flag(o,LV_OBJ_FLAG_HIDDEN);}
lv_obj_t* container(lv_obj_t*p,int x,int y,int w,int h){auto* o=lv_obj_create(p);lv_obj_remove_style_all(o);lv_obj_set_pos(o,x,y);lv_obj_set_size(o,w,h);lv_obj_remove_flag(o,LV_OBJ_FLAG_SCROLLABLE);return o;}
void set_text(lv_obj_t* label,const char* text){auto normalized=display_text(text);lv_label_set_text(label,normalized.c_str());}
lv_obj_t* label(lv_obj_t*p,const char* text,int x,int y,int w){auto* o=lv_label_create(p);set_text(o,text);lv_obj_set_pos(o,x,y);lv_obj_set_width(o,w);lv_obj_set_style_text_font(o,&pet_font,0);lv_obj_set_style_text_color(o,lv_color_hex(0xd7e1fc),0);lv_obj_set_style_text_align(o,LV_TEXT_ALIGN_CENTER,0);return o;}
void click(lv_event_t*e){auto raw=reinterpret_cast<intptr_t>(lv_event_get_user_data(e));
 if(raw>=100){sink({UiAction::Type::Focus,int(raw-100)});return;}
 if(raw>=20&&raw<=22){sink({UiAction::Type::Screen,int(raw-20)});return;}
 switch(raw){case 1:sink({UiAction::Type::Touch});break;case 2:sink({UiAction::Type::ToggleTimer});break;case 3:sink({UiAction::Type::ResetTimer});break;case 4:sink({UiAction::Type::Ack});break;case 5:sink({UiAction::Type::Quiet});break;case 6:sink({UiAction::Type::Sleep});break;case 7:hidden(light_overlay,false);sink({UiAction::Type::Touch});break;case 8:sink({UiAction::Type::Notice,-1});break;case 9:sink({UiAction::Type::Notice,1});break;case 10:sink({UiAction::Type::Preview});break;}
}
lv_obj_t* button(lv_obj_t*p,const char*text,int x,int y,int w,int action){auto* o=lv_button_create(p);lv_obj_set_pos(o,x,y);lv_obj_set_size(o,w,42);lv_obj_set_style_radius(o,15,0);lv_obj_set_style_bg_color(o,lv_color_hex(0x192541),0);lv_obj_set_style_shadow_width(o,0,0);lv_obj_set_style_pad_all(o,0,0);auto* l=label(o,text,0,6,w);lv_obj_add_event_cb(o,click,LV_EVENT_CLICKED,reinterpret_cast<void*>(intptr_t(action)));return l;}
void light_click(lv_event_t* e){
 int value=int(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)));
 if(value==2){hidden(light_overlay,true);sink({UiAction::Type::Touch});}
 else if(value==1)sink({UiAction::Type::AutoDim});
 else sink({UiAction::Type::Brightness,value});
}
lv_obj_t* light_button(lv_obj_t* p,const char* text,int x,int y,int w,int value){
 auto* l=button(p,text,x,y,w,0);lv_obj_add_event_cb(lv_obj_get_parent(l),light_click,LV_EVENT_CLICKED,reinterpret_cast<void*>(intptr_t(value)));return l;
}
void gesture(lv_event_t*){auto* i=lv_indev_active();if(!i)return;auto dir=lv_indev_get_gesture_dir(i);int c=static_cast<int>(current);if(dir==LV_DIR_LEFT)c=(c+1)%3;else if(dir==LV_DIR_RIGHT)c=(c+2)%3;else return;sink({UiAction::Type::Screen,c});}
const char* mood_text(Mood m){switch(m){case Mood::Happy:return "Рад тебя видеть";case Mood::Working:return "Работаем вместе";case Mood::Waiting:return "Жду твоего ответа";case Mood::Done:return "Есть хорошие новости";case Mood::Alert:return "Нужно твоё внимание";case Mood::Sleep:return "До скорого";default:return "Я рядом";}}
}
void ui_init(void (*s)(const UiAction&)){
 sink=s;screen=lv_screen_active();lv_obj_set_style_bg_color(screen,lv_color_hex(0x05080f),0);lv_obj_set_style_bg_opa(screen,LV_OPA_COVER,0);lv_obj_remove_flag(screen,LV_OBJ_FLAG_SCROLLABLE);lv_obj_add_event_cb(screen,gesture,LV_EVENT_GESTURE,nullptr);
 status_init(screen);
 top_controls=container(screen,0,54,480,42);
 quiet_label=button(top_controls,"Тихо",30,0,120,5);button(top_controls,"Свет",180,0,120,7);button(top_controls,"Сон",330,0,120,6);
 pet_page=container(screen,0,100,480,320);
 // Robot has a screen-relative origin; its parent is the full screen to avoid clipping.
 robot=container(screen,82,113,316,238);lv_obj_add_flag(robot,LV_OBJ_FLAG_CLICKABLE);lv_obj_add_event_cb(robot,click,LV_EVENT_CLICKED,reinterpret_cast<void*>(intptr_t(1)));robot_init(robot);
 preview_title=label(pet_page,"",30,255,420);lv_obj_set_height(preview_title,29);lv_label_set_long_mode(preview_title,LV_LABEL_LONG_DOT);
 lv_obj_set_style_text_color(preview_title,lv_color_hex(0xa6bcff),0);
 caption=label(pet_page,"Я рядом",30,285,420);lv_obj_set_height(caption,29);lv_label_set_long_mode(caption,LV_LABEL_LONG_DOT);
 for(auto* o:{preview_title,caption}){lv_obj_add_flag(o,LV_OBJ_FLAG_CLICKABLE);lv_obj_add_event_cb(o,click,LV_EVENT_CLICKED,reinterpret_cast<void*>(intptr_t(10)));}
 bar=lv_bar_create(pet_page);lv_obj_set_pos(bar,90,316);lv_obj_set_size(bar,300,4);lv_bar_set_range(bar,0,100);lv_obj_set_style_bg_color(bar,lv_color_hex(0x13203a),LV_PART_MAIN);lv_obj_set_style_bg_color(bar,lv_color_hex(0x879cff),LV_PART_INDICATOR);
 timer_page=container(screen,0,112,480,300);timer_state=label(timer_page,"Фокус",40,0,400);
 time_label=label(timer_page,"25:00",30,46,420);lv_obj_set_style_text_font(time_label,&lv_font_montserrat_48,0);
 timer_controls=container(timer_page,0,123,480,107);
 button(timer_controls,"15 мин",36,0,128,115);button(timer_controls,"25 мин",176,0,128,125);button(timer_controls,"45 мин",316,0,128,145);
 toggle_label=button(timer_controls,"Начать",66,65,168,2);button(timer_controls,"Сброс",246,65,168,3);
 label(timer_page,"Перерыв начинается по нажатию",10,251,460);
 notice_page=container(screen,0,110,480,300);notice_list=container(notice_page,28,0,424,236);lv_obj_add_flag(notice_list,LV_OBJ_FLAG_SCROLLABLE);lv_obj_set_scroll_dir(notice_list,LV_DIR_VER);
 notice_controls=container(notice_page,0,248,480,42);
 button(notice_controls,"<",28,0,62,8);button(notice_controls,"Прочитано",102,0,276,4);button(notice_controls,">",390,0,62,9);
 bottom_controls=container(screen,0,426,480,42);
 button(bottom_controls,"Питомец",24,0,136,20);button(bottom_controls,"Таймер",172,0,136,21);button(bottom_controls,"События",320,0,136,22);
 attention_frame=container(screen,1,1,478,478);lv_obj_remove_flag(attention_frame,LV_OBJ_FLAG_CLICKABLE);lv_obj_set_style_border_width(attention_frame,5,0);lv_obj_set_style_border_color(attention_frame,lv_color_hex(0x6bdcff),0);lv_obj_set_style_radius(attention_frame,24,0);hidden(attention_frame,true);
 wake_surface=container(screen,0,0,480,480);lv_obj_add_flag(wake_surface,LV_OBJ_FLAG_CLICKABLE);lv_obj_remove_flag(wake_surface,LV_OBJ_FLAG_GESTURE_BUBBLE);lv_obj_add_event_cb(wake_surface,click,LV_EVENT_CLICKED,reinterpret_cast<void*>(intptr_t(1)));hidden(wake_surface,true);
 light_overlay=container(screen,0,0,480,480);lv_obj_add_flag(light_overlay,LV_OBJ_FLAG_CLICKABLE);lv_obj_remove_flag(light_overlay,LV_OBJ_FLAG_GESTURE_BUBBLE);lv_obj_set_style_bg_color(light_overlay,lv_color_hex(0x05080f),0);lv_obj_set_style_bg_opa(light_overlay,LV_OPA_80,0);
 auto* settings=container(light_overlay,30,110,420,280);lv_obj_set_style_bg_color(settings,lv_color_hex(0x111c30),0);lv_obj_set_style_bg_opa(settings,LV_OPA_COVER,0);lv_obj_set_style_radius(settings,18,0);
 brightness_label=label(settings,"Яркость: 65%",10,15,400);
 light_button(settings,"25%",20,58,120,25);light_button(settings,"65%",150,58,120,65);light_button(settings,"100%",280,58,120,100);
 dim_label=light_button(settings,"Автозатемнение: да",20,121,380,1);
 light_button(settings,"Готово",110,205,200,2);hidden(light_overlay,true);
}
void ui_render(const Snapshot&s,Millis n){
 if(!rendered||current!=s.screen){current=s.screen;hidden(pet_page,current!=Screen::Pet);hidden(robot,current!=Screen::Pet);hidden(timer_page,current!=Screen::Timer);hidden(notice_page,current!=Screen::Notifications);rendered=true;}
 for(auto* o:{top_controls,bottom_controls,timer_controls,notice_controls})hidden(o,!s.controls_visible);
 hidden(wake_surface,s.controls_visible);
 hidden(attention_frame,!s.attention_active);
 if(s.attention_active){int pulse=int(70+170*(0.5+0.5*std::sin(double(s.attention_elapsed)/160)));lv_obj_set_style_border_opa(attention_frame,static_cast<lv_opa_t>(pulse),0);}
 char light_text[64];std::snprintf(light_text,sizeof(light_text),"Яркость: %u%%",unsigned(s.brightness));set_text(brightness_label,light_text);set_text(dim_label,s.auto_dim?"Автозатемнение: да":"Автозатемнение: нет");
 if(quiet!=s.quiet){quiet=s.quiet;set_text(quiet_label,quiet?"Тихо: да":"Тихо");}
 char text[64];status_render(s);
 if(current==Screen::Pet){
  bool expanded=!s.controls_visible;auto layout=character_layout(expanded);
  lv_obj_set_height(pet_page,expanded?380:320);
  lv_obj_set_y(preview_title,layout.preview_y-100);lv_obj_set_y(bar,layout.bar_y-100);
  robot_render(s.mood,n,s.attention_active,s.attention_elapsed,expanded);const Notice* preview=nullptr;
  for(const auto& a:s.notices)if(a.id==s.preview_notice_id){preview=&a;break;}
  hidden(preview_title,!preview);lv_obj_set_y(caption,(preview?layout.caption_y:layout.idle_caption_y)-100);
  set_text(preview_title,preview?preview->title.c_str():"");
  set_text(caption,preview?(preview->message.empty()?preview->title.c_str():preview->message.c_str()):mood_text(s.mood));hidden(bar,!s.timer_running);if(s.timer_running){uint32_t total=s.break_offered?300:s.focus_minutes*60;lv_bar_set_value(bar,int(100*(total-s.remaining)/total),LV_ANIM_OFF);}}
 if(current==Screen::Timer){std::snprintf(text,sizeof(text),"%02lu:%02lu",static_cast<unsigned long>(s.remaining/60),static_cast<unsigned long>(s.remaining%60));set_text(time_label,text);set_text(timer_state,s.break_offered?"Перерыв / 5 минут":"Время сосредоточиться");set_text(toggle_label,s.timer_running?"Пауза":"Начать");}
 std::string key=s.active_notice_id;for(auto&a:s.notices)key+=a.id+(a.unread?"!":".");
 if(key!=notices_key||lv_obj_get_child_count(notice_list)==0){notices_key=key;lv_obj_clean(notice_list);int y=0;
  if(s.notices.empty())label(notice_list,"Пока событий нет",0,65,420);
  for(const auto& a:s.notices){if(a.id!=s.active_notice_id)continue;auto* card=container(notice_list,0,y,416,140);lv_obj_set_style_bg_color(card,lv_color_hex(0x111c30),0);lv_obj_set_style_bg_opa(card,LV_OPA_COVER,0);lv_obj_set_style_radius(card,16,0);
   auto* title=label(card,(std::string(a.unread?"* ":"")+a.title).c_str(),12,10,392);lv_obj_set_style_text_color(title,lv_color_hex(a.type==EventType::Alert?0xffbe8c:0xa6bcff),0);lv_label_set_long_mode(title,LV_LABEL_LONG_WRAP);
   lv_obj_update_layout(title);int h=lv_obj_get_height(title);auto* message=label(card,a.message.c_str(),12,18+h,392);lv_label_set_long_mode(message,LV_LABEL_LONG_WRAP);lv_obj_update_layout(message);int total=30+h+lv_obj_get_height(message);lv_obj_set_height(card,total);y+=total+12;
  }lv_obj_scroll_to_y(notice_list,0,LV_ANIM_OFF);
 }
}
}
