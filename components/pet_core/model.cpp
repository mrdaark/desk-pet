#include "pet/model.hpp"
#include <algorithm>
namespace pet {
bool Model::hardware_gesture(ButtonId key,Gesture g,Millis n){
 if(key==ButtonId::Power&&g==Gesture::Hold)return true;
 if(key==ButtonId::User){gesture(g,n);return false;}
 activity_=n;controls_activity_=n;
 if(asleep_){asleep_=false;return false;}
 if(key==ButtonId::Power){
  if(g==Gesture::Single)asleep_=true;
  else if(g==Gesture::Double)set_quiet(!quiet_);
 }else if(g==Gesture::Hold)set_screen(Screen::Pet);
 else set_screen(static_cast<Screen>((static_cast<int>(screen_)+(g==Gesture::Double?2:1))%3));
 return false;
}
void Model::set_focus_minutes(uint32_t n){if((n==15||n==25||n==45)&&!timer_.active()){focus_=n;break_=false;}}
void Model::timer_toggle(Millis n){if(timer_.running())timer_.pause(n);else if(timer_.active())timer_.resume(n);else timer_.start(n,break_?300:focus_*60);activity_=n;}
void Model::timer_reset(){timer_.reset();break_=false;}
const Notice* Model::selected_notice()const{
 for(const auto& a:notices_)if(a.id==selected_id_)return &a;
 for(const auto& a:notices_)if(a.unread&&a.type==EventType::Alert)return &a;
 for(const auto& a:notices_)if(a.unread)return &a;
 return notices_.empty()?nullptr:&notices_.back();
}
const Notice* Model::preview_notice()const{
 for(auto it=notices_.rbegin();it!=notices_.rend();++it)if(it->unread)return &*it;
 return nullptr;
}
void Model::open_preview(){
 if(auto* a=preview_notice()){selected_id_=a->id;screen_=Screen::Notifications;}
}
void Model::set_screen(Screen s){
 if(s==Screen::Notifications&&screen_!=s){selected_id_.clear();if(auto* a=selected_notice())selected_id_=a->id;}
 screen_=s;
}
void Model::cycle_notice(int direction){
 auto* selected=selected_notice();if(!selected)return;
 auto index=static_cast<size_t>(selected-notices_.data());
 index=direction>0?(index+1)%notices_.size():(index+notices_.size()-1)%notices_.size();
 selected_id_=notices_[index].id;
}
void Model::acknowledge(){
 auto* selected=selected_notice();if(!selected)return;
 for(auto& a:notices_)if(a.id==selected->id){a.unread=false;break;}
 selected_id_.clear();
}
void Model::gesture(Gesture g,Millis n){
 activity_=n;controls_activity_=n;if(asleep_){asleep_=false;return;}
 if(g==Gesture::Double){set_screen(static_cast<Screen>((static_cast<int>(screen_)+1)%3));return;}
 if(g==Gesture::Hold){screen_=Screen::Pet;return;}
 if(screen_==Screen::Timer){timer_toggle(n);return;}
 if(screen_==Screen::Notifications){acknowledge();return;}
 if(std::any_of(notices_.begin(),notices_.end(),[](const Notice&a){return a.unread;}))set_screen(Screen::Notifications);
 else happy_until_=n+2000;
}
void Model::touch(Millis n){activity_=n;controls_activity_=n;if(asleep_)asleep_=false;else happy_until_=n+2000;}
bool Model::push_notice(Notice a,Millis n){
 if(a.expires_at<=n||std::find(seen_.begin(),seen_.end(),a.id)!=seen_.end()||std::any_of(notices_.begin(),notices_.end(),[&a](const Notice& v){return v.id==a.id;}))return false;
 if(notices_.size()==10){
  auto it=std::find_if(notices_.begin(),notices_.end(),[](const Notice&v){return !v.unread;});
  if(it==notices_.end())it=std::find_if(notices_.begin(),notices_.end(),[](const Notice&v){return v.type!=EventType::Alert;});
  if(it==notices_.end()){if(a.type!=EventType::Alert)return false;it=notices_.begin();}
  notices_.erase(it);
 }
 seen_.push_back(a.id);if(seen_.size()>64)seen_.pop_front();notices_.push_back(std::move(a));
 if(!quiet_){asleep_=false;activity_=n;attention_started_=n;attention_armed_=true;}
 return true;
}
void Model::set_task(ExternalTask t){
 if(t.state==TaskState::Done||t.state==TaskState::Error){push_notice({"task:"+t.id,t.state==TaskState::Done?EventType::Done:EventType::Alert,t.title,t.state==TaskState::Done?"Задача завершена":"Ошибка задачи",t.updated_at+300000,true},t.updated_at);}
 task_=std::move(t);
}
void Model::tick(Millis n){
 notices_.erase(std::remove_if(notices_.begin(),notices_.end(),[n](const Notice&a){return a.expires_at<=n;}),notices_.end());
 if(task_.state!=TaskState::Idle&&n-task_.updated_at>=120000)task_.state=TaskState::Idle;
 if(timer_.tick(n)){bool was_break=break_;break_=!break_;push_notice({"timer:"+std::to_string(++completion_),EventType::Done,was_break?"Перерыв окончен":"Пора отдохнуть",was_break?"Можно вернуться к работе":"Пять минут для себя",n+300000,true},n);}
}
Snapshot Model::snapshot(Millis n)const{
 Snapshot s;s.screen=screen_;s.focus_minutes=focus_;s.timer_running=timer_.running();s.break_offered=break_;s.remaining=timer_.active()?timer_.remaining_seconds(n):(break_?300:focus_*60);
 s.asleep=asleep_;s.quiet=quiet_;s.dimmed=auto_dim_&&n-activity_>=120000;s.brightness=brightness_;s.wifi=wifi_;s.mqtt=mqtt_;s.notices=notices_;s.task_title=task_.title;
 s.controls_visible=n-controls_activity_<15000;
 s.auto_dim=auto_dim_;s.attention_active=attention_armed_&&!quiet_&&!asleep_&&n>=attention_started_&&n-attention_started_<4000;
 s.attention_elapsed=s.attention_active?n-attention_started_:0;
 if(auto* a=selected_notice())s.active_notice_id=a->id;
 if(auto* a=preview_notice())s.preview_notice_id=a->id;
 if(asleep_)s.mood=Mood::Sleep;
 else if(std::any_of(notices_.begin(),notices_.end(),[](const Notice&a){return a.unread&&a.type==EventType::Alert;}))s.mood=Mood::Alert;
 else if(std::any_of(notices_.begin(),notices_.end(),[](const Notice&a){return a.unread&&a.type==EventType::Done;}))s.mood=Mood::Done;
 else if(task_.state==TaskState::Working)s.mood=Mood::Working;
 else if(task_.state==TaskState::Waiting)s.mood=Mood::Waiting;
 else if(timer_.running())s.mood=Mood::Working;
 else if(n<happy_until_)s.mood=Mood::Happy;
 return s;
}
}
