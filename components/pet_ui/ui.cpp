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
lv_obj_t *screen,*pet_page,*timer_page,*notice_page,*robot,*caption,*preview_title,*time_label,*timer_state,*toggle_label,*notice_list,*quiet_label,*bar,*attention_frame,*menu_overlay,*menu_panel,*timer_controls,*notice_controls,*wake_surface,*light_overlay,*dim_label,*brightness_label;
Screen current=Screen::Pet;bool rendered=false,quiet=false;std::string notices_key;
void hidden(lv_obj_t* o,bool b){if(b)lv_obj_add_flag(o,LV_OBJ_FLAG_HIDDEN);else lv_obj_remove_flag(o,LV_OBJ_FLAG_HIDDEN);}
lv_obj_t* container(lv_obj_t*p,int x,int y,int w,int h){auto* o=lv_obj_create(p);lv_obj_remove_style_all(o);lv_obj_set_pos(o,x,y);lv_obj_set_size(o,w,h);lv_obj_remove_flag(o,LV_OBJ_FLAG_SCROLLABLE);return o;}
void set_text(lv_obj_t* label,const char* text){auto normalized=display_text(text);lv_label_set_text(label,normalized.c_str());}
lv_obj_t* label(lv_obj_t*p,const char* text,int x,int y,int w){auto* o=lv_label_create(p);set_text(o,text);lv_obj_set_pos(o,x,y);lv_obj_set_width(o,w);lv_obj_set_style_text_font(o,&pet_font,0);lv_obj_set_style_text_color(o,lv_color_hex(0xd7e1fc),0);lv_obj_set_style_text_align(o,LV_TEXT_ALIGN_CENTER,0);return o;}
void close_menu(){hidden(menu_overlay,true);}
void click(lv_event_t*e){auto raw=reinterpret_cast<intptr_t>(lv_event_get_user_data(e));
 if(raw>=100){sink({UiAction::Type::Focus,int(raw-100)});return;}
 if(raw>=20&&raw<=22){close_menu();sink({UiAction::Type::Screen,int(raw-20)});return;}
 switch(raw){case 1:sink({UiAction::Type::Touch});break;case 2:sink({UiAction::Type::ToggleTimer});break;case 3:sink({UiAction::Type::ResetTimer});break;case 4:close_menu();sink({UiAction::Type::Ack});break;case 5:sink({UiAction::Type::Quiet});break;case 6:close_menu();sink({UiAction::Type::Sleep});break;case 7:close_menu();hidden(light_overlay,false);sink({UiAction::Type::Touch});break;case 8:close_menu();sink({UiAction::Type::Notice,-1});break;case 9:close_menu();sink({UiAction::Type::Notice,1});break;case 10:sink({UiAction::Type::Preview});break;
 case 11:hidden(menu_overlay,!lv_obj_has_flag(menu_overlay,LV_OBJ_FLAG_HIDDEN));sink({UiAction::Type::Touch});break;
 case 12:close_menu();sink({UiAction::Type::Touch});break;}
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
void gesture(lv_event_t*){if(!lv_obj_has_flag(menu_overlay,LV_OBJ_FLAG_HIDDEN)||!lv_obj_has_flag(light_overlay,LV_OBJ_FLAG_HIDDEN))return;auto* i=lv_indev_active();if(!i)return;auto dir=lv_indev_get_gesture_dir(i);int c=static_cast<int>(current);if(dir==LV_DIR_LEFT)c=(c+1)%3;else if(dir==LV_DIR_RIGHT)c=(c+2)%3;else return;sink({UiAction::Type::Screen,c});}
const char* mood_text(Mood m){switch(m){case Mood::Happy:return "Рад тебя видеть";case Mood::Working:return "Работаем вместе";case Mood::Waiting:return "Жду твоего ответа";case Mood::Done:return "Есть хорошие новости";case Mood::Alert:return "Нужно твоё внимание";case Mood::Sleep:return "До скорого";default:return "Я рядом";}}
}
void ui_init(void (*s)(const UiAction&)){
 sink=s;screen=lv_screen_active();lv_obj_set_style_bg_color(screen,lv_color_hex(0x05080f),0);lv_obj_set_style_bg_opa(screen,LV_OPA_COVER,0);lv_obj_remove_flag(screen,LV_OBJ_FLAG_SCROLLABLE);lv_obj_add_event_cb(screen,gesture,LV_EVENT_GESTURE,nullptr);
 status_init(screen);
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
 label(timer_page,"Управление таймером в меню",10,251,460);
 notice_page=container(screen,0,70,480,390);notice_list=container(notice_page,28,0,424,390);lv_obj_add_flag(notice_list,LV_OBJ_FLAG_SCROLLABLE);lv_obj_set_scroll_dir(notice_list,LV_DIR_VER);
 attention_frame=container(screen,1,1,478,478);lv_obj_remove_flag(attention_frame,LV_OBJ_FLAG_CLICKABLE);lv_obj_set_style_border_width(attention_frame,5,0);lv_obj_set_style_border_color(attention_frame,lv_color_hex(0x6bdcff),0);lv_obj_set_style_radius(attention_frame,24,0);hidden(attention_frame,true);
 // The launcher remains available after the old control timeout. Draw its icon as
 // shapes: the bundled Russian font has no hamburger glyph.
 auto* menu_label=button(screen,"",24,6,48,11);auto* launcher=lv_obj_get_parent(menu_label);
 for(int y:{12,20,28}){auto* line=container(launcher,12,y,24,2);lv_obj_remove_flag(line,LV_OBJ_FLAG_CLICKABLE);lv_obj_set_style_bg_color(line,lv_color_hex(0xd7e1fc),0);lv_obj_set_style_bg_opa(line,LV_OPA_COVER,0);}
 menu_overlay=container(screen,0,0,480,480);lv_obj_add_flag(menu_overlay,LV_OBJ_FLAG_CLICKABLE);
 lv_obj_remove_flag(menu_overlay,LV_OBJ_FLAG_GESTURE_BUBBLE);lv_obj_set_style_bg_color(menu_overlay,lv_color_hex(0x05080f),0);lv_obj_set_style_bg_opa(menu_overlay,LV_OPA_80,0);
 lv_obj_add_event_cb(menu_overlay,click,LV_EVENT_CLICKED,reinterpret_cast<void*>(intptr_t(12)));
 menu_panel=container(menu_overlay,16,62,448,402);lv_obj_add_flag(menu_panel,LV_OBJ_FLAG_CLICKABLE);
 lv_obj_remove_flag(menu_panel,LV_OBJ_FLAG_EVENT_BUBBLE);lv_obj_remove_flag(menu_panel,LV_OBJ_FLAG_GESTURE_BUBBLE);
 lv_obj_set_style_bg_color(menu_panel,lv_color_hex(0x111c30),0);lv_obj_set_style_bg_opa(menu_panel,LV_OPA_COVER,0);lv_obj_set_style_radius(menu_panel,18,0);
 label(menu_panel,"Меню",20,12,340);button(menu_panel,"X",382,4,50,12);
 button(menu_panel,"Питомец",16,58,128,20);button(menu_panel,"Таймер",160,58,128,21);button(menu_panel,"События",304,58,128,22);
 quiet_label=button(menu_panel,"Тихо",16,116,128,5);button(menu_panel,"Свет",160,116,128,7);button(menu_panel,"Сон",304,116,128,6);
 timer_controls=container(menu_panel,0,180,448,202);
 label(timer_controls,"Таймер фокуса",16,0,416);
 button(timer_controls,"15 мин",16,48,128,115);button(timer_controls,"25 мин",160,48,128,125);button(timer_controls,"45 мин",304,48,128,145);
 toggle_label=button(timer_controls,"Начать",42,116,176,2);button(timer_controls,"Сброс",230,116,176,3);
 notice_controls=container(menu_panel,0,180,448,202);
 label(notice_controls,"Действия с событием",16,0,416);
 button(notice_controls,"<",16,72,62,8);button(notice_controls,"Прочитано",90,72,268,4);button(notice_controls,">",370,72,62,9);
 hidden(menu_overlay,true);
 wake_surface=container(screen,0,0,480,480);lv_obj_add_flag(wake_surface,LV_OBJ_FLAG_CLICKABLE);lv_obj_remove_flag(wake_surface,LV_OBJ_FLAG_GESTURE_BUBBLE);lv_obj_add_event_cb(wake_surface,click,LV_EVENT_CLICKED,reinterpret_cast<void*>(intptr_t(1)));hidden(wake_surface,true);
 light_overlay=container(screen,0,0,480,480);lv_obj_add_flag(light_overlay,LV_OBJ_FLAG_CLICKABLE);lv_obj_remove_flag(light_overlay,LV_OBJ_FLAG_GESTURE_BUBBLE);lv_obj_set_style_bg_color(light_overlay,lv_color_hex(0x05080f),0);lv_obj_set_style_bg_opa(light_overlay,LV_OPA_80,0);
 auto* settings=container(light_overlay,30,110,420,280);lv_obj_set_style_bg_color(settings,lv_color_hex(0x111c30),0);lv_obj_set_style_bg_opa(settings,LV_OPA_COVER,0);lv_obj_set_style_radius(settings,18,0);
 brightness_label=label(settings,"Яркость: 65%",10,15,400);
 light_button(settings,"25%",20,58,120,25);light_button(settings,"65%",150,58,120,65);light_button(settings,"100%",280,58,120,100);
 dim_label=light_button(settings,"Автозатемнение: да",20,121,380,1);
 light_button(settings,"Готово",110,205,200,2);hidden(light_overlay,true);
}
void ui_render(const Snapshot&s,Millis n){
 if(!rendered||current!=s.screen){close_menu();hidden(light_overlay,true);current=s.screen;hidden(pet_page,current!=Screen::Pet);hidden(robot,current!=Screen::Pet);hidden(timer_page,current!=Screen::Timer);hidden(notice_page,current!=Screen::Notifications);rendered=true;}
 hidden(timer_controls,current!=Screen::Timer);hidden(notice_controls,current!=Screen::Notifications);
 // Sleeping consumes the first tap; an awake screen never needs a wake overlay.
 hidden(wake_surface,!s.asleep);
 if(s.asleep){close_menu();hidden(light_overlay,true);}
 hidden(attention_frame,!s.attention_active);
 if(s.attention_active){int pulse=int(70+170*(0.5+0.5*std::sin(double(s.attention_elapsed)/160)));lv_obj_set_style_border_opa(attention_frame,static_cast<lv_opa_t>(pulse),0);}
 char light_text[64];std::snprintf(light_text,sizeof(light_text),"Яркость: %u%%",unsigned(s.brightness));set_text(brightness_label,light_text);set_text(dim_label,s.auto_dim?"Автозатемнение: да":"Автозатемнение: нет");
 if(quiet!=s.quiet){quiet=s.quiet;set_text(quiet_label,quiet?"Тихо: да":"Тихо");}
 char text[64];status_render(s);
 if(current==Screen::Pet){
  bool expanded=true;auto layout=character_layout(expanded);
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
