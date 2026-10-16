#pragma once
#include "pet/timer.hpp"
#include <deque>
namespace pet {
class Model {
 Screen screen_=Screen::Pet; Timer timer_; uint32_t focus_=25;
 bool auto_dim_=true,attention_armed_=false; Millis attention_started_=0,controls_activity_=0;
 bool break_=false, asleep_=false, quiet_=false, wifi_=false,mqtt_=false;
 uint8_t brightness_=65; Millis activity_=0,happy_until_=0; unsigned completion_=0;
 std::vector<Notice> notices_; std::deque<std::string> seen_; ExternalTask task_;std::string selected_id_;
 const Notice* selected_notice()const;
 const Notice* preview_notice()const;
public:
 // Returns true only for an explicit power-off hold, including while asleep.
 bool hardware_gesture(ButtonId,Gesture,Millis);
 void gesture(Gesture,Millis); void set_screen(Screen);void cycle_notice(int direction);
 void set_focus_minutes(uint32_t); bool push_notice(Notice,Millis);
 void set_task(ExternalTask); void set_quiet(bool b){quiet_=b;if(b)attention_armed_=false;}
 void set_auto_dim(bool b){auto_dim_=b;}
 void set_sleep(bool b){asleep_=b;} void set_brightness(uint8_t b){brightness_=b>100?100:b;}
 void set_connection(bool w,bool m){wifi_=w;mqtt_=m;}
 void touch(Millis); void tick(Millis); Snapshot snapshot(Millis)const;
 void timer_toggle(Millis); void timer_reset(); void acknowledge(); void open_preview();
};
}
