#include "pet/ui.hpp"
#include "pet/robot.hpp"
#include "lvgl.h"
#include <cassert>
#include <iostream>
extern const lv_font_t pet_font{};
static bool expanded=false;
namespace pet {
void robot_init(lv_obj_t*){}
void robot_render(Mood,Millis,bool,Millis,bool e){expanded=e;}
}
static std::vector<pet::UiAction> actions;
static void receive(const pet::UiAction& a){actions.push_back(a);}
static bool visible(lv_obj_t* o){return o&&!(o->flags&LV_OBJ_FLAG_HIDDEN)&&(!o->parent||visible(o->parent));}
static lv_obj_t* text(lv_obj_t* p,const std::string& s){if(p->text==s)return p;for(auto* c:p->children)if(auto* r=text(c,s))return r;return nullptr;}
static lv_obj_t* launcher(){for(auto* o:test_screen.children)if(o->x==24&&o->y<=12&&o->w==48&&!o->callbacks.empty())return o;return nullptr;}
static void click_text(const std::string& s){auto* l=text(&test_screen,s);assert(visible(l));test_click(l->parent);}
static void expect(pet::UiAction::Type t,int value=0){assert(!actions.empty()&&actions.back().type==t&&actions.back().value==value);}
int main(){
 pet::ui_init(receive);pet::Snapshot s;pet::ui_render(s,0);
 auto* menu=launcher();assert(menu&&"A persistent menu button is required at top left");
 assert(expanded);assert(!visible(text(&test_screen,"Тихо")));assert(!visible(text(&test_screen,"Питомец")));
 s.controls_visible=false;pet::ui_render(s,20000);assert(visible(menu)&&expanded);
 test_click(menu);expect(pet::UiAction::Type::Touch);
 assert(visible(text(&test_screen,"Тихо"))&&visible(text(&test_screen,"Питомец")));
 click_text("X");assert(!visible(text(&test_screen,"Тихо")));
 test_click(menu);auto* backdrop=text(&test_screen,"Тихо")->parent->parent->parent;
 test_click(backdrop);assert(!visible(text(&test_screen,"Тихо"))); // Outside tap dismisses.
 test_click(menu);click_text("Таймер");expect(pet::UiAction::Type::Screen,1);
 s.screen=pet::Screen::Timer;pet::ui_render(s,21000);
 assert(!visible(text(&test_screen,"25 мин")));
 test_click(menu);click_text("25 мин");expect(pet::UiAction::Type::Focus,25);
 click_text("Начать");expect(pet::UiAction::Type::ToggleTimer);
 s.timer_running=true;pet::ui_render(s,21040);assert(visible(text(&test_screen,"Пауза")));
 click_text("Сброс");expect(pet::UiAction::Type::ResetTimer);
 click_text("События");s.screen=pet::Screen::Notifications;pet::ui_render(s,22000);
 test_click(menu);assert(!visible(text(&test_screen,"25 мин")));
 click_text(">");expect(pet::UiAction::Type::Notice,1);assert(!visible(text(&test_screen,"Прочитано")));
 test_click(menu);click_text("Прочитано");expect(pet::UiAction::Type::Ack);
 test_click(menu);click_text("Свет");assert(visible(text(&test_screen,"25%"))&&!visible(text(&test_screen,"Тихо")));
 click_text("25%");expect(pet::UiAction::Type::Brightness,25);
 click_text("Автозатемнение: да");expect(pet::UiAction::Type::AutoDim);
 click_text("Готово");assert(!visible(text(&test_screen,"25%")));
 test_click(menu);click_text("Сон");expect(pet::UiAction::Type::Sleep);
 s.asleep=true;pet::ui_render(s,23000);assert(!visible(text(&test_screen,"Тихо")));
 s.asleep=false;s.screen=pet::Screen::Pet;pet::ui_render(s,24000);assert(expanded);
 test_click(menu);s.screen=pet::Screen::Timer;pet::ui_render(s,25000);assert(!visible(text(&test_screen,"Тихо"))); // Hardware navigation dismisses.
 std::cout<<"ui: persistent launcher, modal menu, contextual controls, sleep and expanded pet passed\n";
}
