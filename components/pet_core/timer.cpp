#include "pet/timer.hpp"
namespace pet {
void Timer::start(Millis n,uint32_t sec){left_=Millis(sec)*1000;since_=n;running_=sec>0;armed_=sec>0;}
void Timer::pause(Millis n){if(running_){Millis elapsed=n-since_;left_=elapsed>=left_?0:left_-elapsed;running_=false;}}
void Timer::resume(Millis n){if(armed_&&left_){since_=n;running_=true;}}
void Timer::reset(){left_=0;running_=armed_=false;}
uint32_t Timer::remaining_seconds(Millis n)const{Millis left=left_;if(running_){Millis elapsed=n-since_;left=elapsed>=left?0:left-elapsed;}return (left+999)/1000;}
bool Timer::tick(Millis n){if(armed_&&remaining_seconds(n)==0){reset();return true;}return false;}
}
