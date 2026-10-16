#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace pet {
using Millis=uint64_t;
enum class Screen { Pet, Timer, Notifications };
enum class Gesture { Single, Double, Hold };
enum class ButtonId { User, Boot, Power };
enum class EventType { Info, Done, Alert };
enum class TaskState { Idle, Working, Waiting, Done, Error };
enum class Mood { Idle, Happy, Working, Waiting, Done, Alert, Sleep };
struct Notice { std::string id; EventType type=EventType::Info; std::string title, message; Millis expires_at=0; bool unread=true; };
struct ExternalTask { std::string id; TaskState state=TaskState::Idle; std::string title; Millis updated_at=0; };
struct BatteryStatus {bool present=false,charging=false;int percent=-1;};
struct Snapshot {
 BatteryStatus battery;
 Screen screen=Screen::Pet; Mood mood=Mood::Idle;
 uint32_t remaining=1500, focus_minutes=25; bool timer_running=false, break_offered=false;
 bool asleep=false, quiet=false, dimmed=false, wifi=false, mqtt=false;
 bool auto_dim=true,attention_active=false,controls_visible=true; Millis attention_elapsed=0;
 uint8_t brightness=65; std::vector<Notice> notices; std::string task_title,active_notice_id,preview_notice_id;
};
}
