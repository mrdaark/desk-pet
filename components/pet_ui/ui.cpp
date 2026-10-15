#include "pet/ui.hpp"
#include "pet/robot.hpp"
#include "lvgl.h"
#include <string>
#include <cstdio>
LV_FONT_DECLARE(pet_font)
namespace pet {
namespace {
void (*sink)(const UiAction&);
lv_obj_t *screen,*pet_page,*timer_page,*notice_page,*robot,*caption,*preview_title,*connection_label,*time_label,*timer_state,*toggle_label,*notice_list,*quiet_label,*bar;
Screen current=Screen::Pet;bool rendered=false,quiet=false;std::string notices_key;
void hidden(lv_obj_t* o,bool b){if(b)lv_obj_add_flag(o,LV_OBJ_FLAG_HIDDEN);else lv_obj_remove_flag(o,LV_OBJ_FLAG_HIDDEN);}
lv_obj_t* container(lv_obj_t*p,int x,int y,int w,int h){auto* o=lv_obj_create(p);lv_obj_remove_style_all(o);lv_obj_set_pos(o,x,y);lv_obj_set_size(o,w,h);lv_obj_remove_flag(o,LV_OBJ_FLAG_SCROLLABLE);return o;}
lv_obj_t* label(lv_obj_t*p,const char* text,int x,int y,int w){auto* o=lv_label_create(p);lv_label_set_text(o,text);lv_obj_set_pos(o,x,y);lv_obj_set_width(o,w);lv_obj_set_style_text_font(o,&pet_font,0);lv_obj_set_style_text_color(o,lv_color_hex(0xd7e1fc),0);lv_obj_set_style_text_align(o,LV_TEXT_ALIGN_CENTER,0);return o;}
void click(lv_event_t*e){auto raw=reinterpret_cast<intptr_t>(lv_event_get_user_data(e));
 if(raw>=100){sink({UiAction::Type::Focus,int(raw-100)});return;}
 if(raw>=20&&raw<=22){sink({UiAction::Type::Screen,int(raw-20)});return;}
 switch(raw){case 1:sink({UiAction::Type::Touch});break;case 2:sink({UiAction::Type::ToggleTimer});break;case 3:sink({UiAction::Type::ResetTimer});break;case 4:sink({UiAction::Type::Ack});break;case 5:sink({UiAction::Type::Quiet});break;case 6:sink({UiAction::Type::Sleep});break;case 7:sink({UiAction::Type::Brightness});break;case 8:sink({UiAction::Type::Notice,-1});break;case 9:sink({UiAction::Type::Notice,1});break;case 10:sink({UiAction::Type::Preview});break;}
}
lv_obj_t* button(lv_obj_t*p,const char*text,int x,int y,int w,int action){auto* o=lv_button_create(p);lv_obj_set_pos(o,x,y);lv_obj_set_size(o,w,42);lv_obj_set_style_radius(o,15,0);lv_obj_set_style_bg_color(o,lv_color_hex(0x192541),0);lv_obj_set_style_shadow_width(o,0,0);lv_obj_set_style_pad_all(o,0,0);auto* l=label(o,text,0,6,w);lv_obj_add_event_cb(o,click,LV_EVENT_CLICKED,reinterpret_cast<void*>(intptr_t(action)));return l;}
void gesture(lv_event_t*){auto* i=lv_indev_active();if(!i)return;auto dir=lv_indev_get_gesture_dir(i);int c=static_cast<int>(current);if(dir==LV_DIR_LEFT)c=(c+1)%3;else if(dir==LV_DIR_RIGHT)c=(c+2)%3;else return;sink({UiAction::Type::Screen,c});}
const char* mood_text(Mood m){switch(m){case Mood::Happy:return "Рад тебя видеть";case Mood::Working:return "Работаем вместе";case Mood::Waiting:return "Жду твоего ответа";case Mood::Done:return "Есть хорошие новости";case Mood::Alert:return "Нужно твоё внимание";case Mood::Sleep:return "До скорого";default:return "Я рядом";}}
}
void ui_init(void (*s)(const UiAction&)){
 sink=s;screen=lv_screen_active();lv_obj_set_style_bg_color(screen,lv_color_hex(0x05080f),0);lv_obj_set_style_bg_opa(screen,LV_OPA_COVER,0);lv_obj_remove_flag(screen,LV_OBJ_FLAG_SCROLLABLE);lv_obj_add_event_cb(screen,gesture,LV_EVENT_GESTURE,nullptr);
 connection_label=label(screen,"DESK PET / offline",0,16,480);lv_obj_set_style_text_color(connection_label,lv_color_hex(0x7183a5),0);
 quiet_label=button(screen,"Тихо",30,54,120,5);button(screen,"Свет",180,54,120,7);button(screen,"Сон",330,54,120,6);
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
 button(timer_page,"15 мин",36,123,128,115);button(timer_page,"25 мин",176,123,128,125);button(timer_page,"45 мин",316,123,128,145);
 toggle_label=button(timer_page,"Начать",66,188,168,2);button(timer_page,"Сброс",246,188,168,3);
 label(timer_page,"Перерыв начинается по нажатию",10,251,460);
 notice_page=container(screen,0,110,480,300);notice_list=container(notice_page,28,0,424,236);lv_obj_add_flag(notice_list,LV_OBJ_FLAG_SCROLLABLE);lv_obj_set_scroll_dir(notice_list,LV_DIR_VER);
 button(notice_page,"<",28,248,62,8);button(notice_page,"Прочитано",102,248,276,4);button(notice_page,">",390,248,62,9);
 button(screen,"Питомец",24,426,136,20);button(screen,"Таймер",172,426,136,21);button(screen,"События",320,426,136,22);
}
void ui_render(const Snapshot&s,Millis n){
 if(!rendered||current!=s.screen){current=s.screen;hidden(pet_page,current!=Screen::Pet);hidden(robot,current!=Screen::Pet);hidden(timer_page,current!=Screen::Timer);hidden(notice_page,current!=Screen::Notifications);rendered=true;}
 if(quiet!=s.quiet){quiet=s.quiet;lv_label_set_text(quiet_label,quiet?"Тихо: да":"Тихо");}
 char text[64];unsigned unread=0;for(auto&a:s.notices)if(a.unread)++unread;
 std::snprintf(text,sizeof(text),"%s / %u",s.mqtt?"MQTT online":s.wifi?"Wi-Fi online":"offline",unread);lv_label_set_text(connection_label,text);
 if(current==Screen::Pet){robot_render(s.mood,n);const Notice* preview=nullptr;
  for(const auto& a:s.notices)if(a.id==s.preview_notice_id){preview=&a;break;}
  hidden(preview_title,!preview);lv_obj_set_y(caption,preview?285:265);
  lv_label_set_text(preview_title,preview?preview->title.c_str():"");
  lv_label_set_text(caption,preview?(preview->message.empty()?preview->title.c_str():preview->message.c_str()):mood_text(s.mood));hidden(bar,!s.timer_running);if(s.timer_running){uint32_t total=s.break_offered?300:s.focus_minutes*60;lv_bar_set_value(bar,int(100*(total-s.remaining)/total),LV_ANIM_OFF);}}
 if(current==Screen::Timer){std::snprintf(text,sizeof(text),"%02lu:%02lu",static_cast<unsigned long>(s.remaining/60),static_cast<unsigned long>(s.remaining%60));lv_label_set_text(time_label,text);lv_label_set_text(timer_state,s.break_offered?"Перерыв / 5 минут":"Время сосредоточиться");lv_label_set_text(toggle_label,s.timer_running?"Пауза":"Начать");}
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
