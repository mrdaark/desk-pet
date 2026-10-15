#pragma once
#include "pet/types.hpp"
namespace pet {
class Timer {
 Millis left_=0, since_=0; bool running_=false, armed_=false;
public:
 void start(Millis now,uint32_t seconds);
 void pause(Millis now); void resume(Millis now); void reset();
 uint32_t remaining_seconds(Millis now) const;
 bool tick(Millis now); bool running() const { return running_; }
 bool active() const { return armed_; }
};
}
