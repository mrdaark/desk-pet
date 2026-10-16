#include "pet/button.hpp"
namespace pet {
std::optional<Gesture> Button::update(bool p,Millis n){
 if(!init_){init_=true;raw_=stable_=p;raw_at_=n;ready_=!p;return {};}
 if(p!=raw_){raw_=p;raw_at_=n;}
 if(!ready_){if(!raw_&&n-raw_at_>=30){ready_=true;stable_=false;}return {};}
 if(raw_!=stable_&&n-raw_at_>=30){
  stable_=raw_;
  if(stable_){down_=n;held_=false;}
  else if(!held_){if(pending_&&n-released_<=300){pending_=false;return Gesture::Double;}pending_=true;released_=n;}
 }
 if(stable_&&!held_&&n-down_>=hold_ms_){held_=true;pending_=false;return Gesture::Hold;}
 if(pending_&&!raw_&&!stable_&&n-released_>=300){pending_=false;return Gesture::Single;}
 return {};
}
}
