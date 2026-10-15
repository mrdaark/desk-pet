#pragma once
#include "pet/types.hpp"
#include <optional>
namespace pet {
class Button {
 bool init_=false, ready_=false, raw_=false, stable_=false, held_=false, pending_=false;
 Millis raw_at_=0, down_=0, released_=0;
public: std::optional<Gesture> update(bool pressed,Millis now);
};
}
