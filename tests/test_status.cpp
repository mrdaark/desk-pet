#include "pet/status.hpp"
#include <cassert>
#include <iostream>
static bool hidden(lv_obj_t* o){return (o->flags&LV_OBJ_FLAG_HIDDEN)!=0;}
int main(){
 lv_obj_t screen;pet::status_init(&screen);
 assert(screen.children.size()==1);
 auto* row=screen.children[0];assert(row->x==24&&row->w==432);
 assert(row->children.size()==4);
 auto* battery=row->children[0];auto* wifi=row->children[1];
 auto* mqtt=row->children[2];auto* events=row->children[3];
 pet::Snapshot s;pet::status_render(s);
 assert(hidden(battery)&&!hidden(wifi)&&!hidden(mqtt));
 assert(!hidden(wifi->children.back())&&!hidden(mqtt->children.back())); // Offline slashes.
 assert(events->children.back()->text=="0");
 assert(wifi->x>mqtt->x&&mqtt->x>events->x);
 int wifi_without_battery=wifi->x;
 s.wifi=true;s.mqtt=true;s.battery={true,false,73};
 s.notices={{"1",pet::EventType::Info,"a","",999,true},{"2",pet::EventType::Info,"b","",999,false}};
 pet::status_render(s);
 assert(!hidden(battery)&&battery->x>wifi->x&&wifi->x<wifi_without_battery);
 assert(hidden(wifi->children.back())&&hidden(mqtt->children.back()));
 assert(battery->children.back()->text=="73%");
 assert(events->children.back()->text=="1");
 s.mqtt=false;pet::status_render(s);assert(hidden(wifi->children.back())&&!hidden(mqtt->children.back()));s.mqtt=true;
 s.battery.charging=true;pet::status_render(s);assert(!hidden(battery->children[3])&&!hidden(battery->children[4]));
 s.battery.charging=false;pet::status_render(s);assert(hidden(battery->children[3])&&hidden(battery->children[4]));
 s.battery.percent=-1;pet::status_render(s);assert(battery->children.back()->text=="?");
 s.battery.percent=0;pet::status_render(s);assert(battery->children.back()->text=="0%");
 s.wifi=false;pet::status_render(s);assert(!hidden(mqtt->children.back())); // No stale MQTT online without Wi-Fi.
 s.battery.present=false;pet::status_render(s);assert(hidden(battery)&&wifi->x==wifi_without_battery);
 std::cout<<"status: battery presence, independent connection icons and unread counter passed\n";
}
