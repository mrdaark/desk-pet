#include "pet/model.hpp"
#include "pet/button.hpp"
#include <cassert>
#include <iostream>
using namespace pet;
int main() {
  Timer t; t.start(0,1500); assert(t.remaining_seconds(0)==1500);
  t.pause(10000); assert(t.remaining_seconds(30000)==1490);
  t.resume(30000); assert(t.remaining_seconds(30000)==1490);
  assert(!t.tick(1519999)); assert(t.tick(1520000)); assert(!t.tick(1520001));
  t.start(1ULL<<40,1); assert(t.tick((1ULL<<40)+1000)); t.reset(); assert(t.remaining_seconds(0)==0);
  t.start(0,1);t.pause(1000);assert(t.tick(1000));assert(!t.tick(1001));
  Button b; b.update(false,0); b.update(false,31);
  assert(!b.update(true,40)); assert(!b.update(false,50)); assert(!b.update(false,100));
  assert(!b.update(true,200)); assert(!b.update(true,231));
  assert(!b.update(false,250)); assert(!b.update(false,281));
  assert(!b.update(false,580)); assert(b.update(false,581)==Gesture::Single);
  b.update(true,700); b.update(true,731); b.update(false,760); b.update(false,791);
  b.update(true,850); b.update(true,881); b.update(false,910);
  assert(b.update(false,941)==Gesture::Double); assert(!b.update(false,1300));
  b.update(true,1400); b.update(true,1431); assert(b.update(true,2431)==Gesture::Hold);
  assert(!b.update(true,3000)); b.update(false,3100); b.update(false,3131); assert(!b.update(false,3500));
  Button boot; boot.update(true,0); assert(!boot.update(true,2000)); boot.update(false,2100); boot.update(false,2131); assert(!boot.update(false,2500));
  Model m; m.set_screen(Screen::Timer); m.gesture(Gesture::Single,0);
  assert(m.snapshot(0).timer_running); m.gesture(Gesture::Hold,100); assert(m.snapshot(100).screen==Screen::Pet);
  m.tick(1500000); auto s=m.snapshot(1500000); assert(!s.timer_running); assert(s.break_offered); assert(s.remaining==300); assert(s.mood==Mood::Done);
  m.gesture(Gesture::Double,1500001); assert(m.snapshot(1500001).screen==Screen::Timer);
  m.gesture(Gesture::Single,1500002); assert(m.snapshot(1500002).timer_running);
  Model q; assert(q.push_notice({"a",EventType::Alert,"Alert","!",10000,true},0));
  assert(!q.push_notice({"a",EventType::Done,"duplicate","",10000,true},0));
  q.set_task({"job",TaskState::Working,"Build",0}); assert(q.snapshot(0).mood==Mood::Alert);
  q.gesture(Gesture::Single,10); assert(q.snapshot(10).screen==Screen::Notifications);
  q.gesture(Gesture::Single,20); assert(q.snapshot(20).mood==Mood::Working);
  q.tick(120000); assert(q.snapshot(120000).mood==Mood::Idle);
  Model full; for(int i=0;i<10;i++) assert(full.push_notice({std::to_string(i),EventType::Alert,"Alert","",10000,true},0));
  assert(!full.push_notice({"info",EventType::Info,"Info","",10000,true},0)); assert(full.snapshot(0).notices.size()==10);
  full.tick(10000); assert(full.snapshot(10000).notices.empty());
  Model churn;churn.push_notice({"persistent",EventType::Alert,"Alert","",999999,true},0);
  for(int i=0;i<70;i++)churn.push_notice({"noise-"+std::to_string(i),EventType::Info,"Info","",999999,true},0);
  assert(!churn.push_notice({"persistent",EventType::Alert,"Duplicate","",999999,true},0));
  Notice defaults;assert(defaults.type==EventType::Info&&defaults.expires_at==0);
  Model reading;reading.push_notice({"old",EventType::Alert,"Old alert","",99999,true},0);
  reading.push_notice({"new",EventType::Info,"New message","",99999,true},0);
  reading.set_screen(Screen::Notifications);assert(reading.snapshot(0).active_notice_id=="old");
  reading.cycle_notice(1);assert(reading.snapshot(0).active_notice_id=="new");
  reading.acknowledge();auto viewed=reading.snapshot(0);
  assert(viewed.notices[0].unread&&!viewed.notices[1].unread);assert(viewed.active_notice_id=="old");
  Model sleepy; sleepy.set_sleep(true); sleepy.set_quiet(true); sleepy.push_notice({"d",EventType::Done,"Done","",999999,true},0);
  assert(sleepy.snapshot(0).asleep); sleepy.gesture(Gesture::Single,1); assert(!sleepy.snapshot(1).asleep); assert(sleepy.snapshot(1).screen==Screen::Pet);
  sleepy.tick(120001); assert(sleepy.snapshot(120001).dimmed);
  sleepy.touch(120002); assert(!sleepy.snapshot(120002).dimmed); assert(sleepy.snapshot(120002).mood==Mood::Done);
  Model focus; focus.set_focus_minutes(45); assert(focus.snapshot(0).remaining==2700); focus.set_focus_minutes(17); assert(focus.snapshot(0).remaining==2700);
  focus.set_task({"j",TaskState::Done,"Built",10}); assert(focus.snapshot(10).mood==Mood::Done);
  Model preview;
  preview.push_notice({"first",EventType::Alert,"Old question","Old text",10000,true},0);
  preview.push_notice({"latest",EventType::Info,"Есть ответ","На связи. Всё работает.",10000,true},1);
  assert(preview.snapshot(1).preview_notice_id=="latest");
  preview.open_preview();auto opened=preview.snapshot(1);
  assert(opened.screen==Screen::Notifications&&opened.active_notice_id=="latest");
  preview.acknowledge();assert(preview.snapshot(2).preview_notice_id=="first");
  preview.open_preview();preview.acknowledge();assert(preview.snapshot(3).preview_notice_id.empty());
  preview.push_notice({"expiring",EventType::Info,"Expiring","Text",5,true},4);
  preview.tick(5);assert(preview.snapshot(5).preview_notice_id.empty());
  Model waking;assert(waking.snapshot(120001).dimmed);
  waking.push_notice({"visible",EventType::Info,"Есть ответ","Preview",999999,true},120001);
  assert(!waking.snapshot(120001).dimmed);
  std::cout<<"core: all timer/button/model scenarios passed\n";
}
