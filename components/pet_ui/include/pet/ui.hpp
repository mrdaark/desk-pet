#pragma once
#include "pet/types.hpp"
namespace pet {
struct UiAction {
 enum class Type { Touch, Screen, Focus, ToggleTimer, ResetTimer, Ack, Quiet, Sleep, Brightness, Notice, Preview, AutoDim } type;
 int value=0;
};
void ui_init(void (*action_sink)(const UiAction&));
void ui_render(const Snapshot&,Millis);
}
