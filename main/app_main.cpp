#include "pet/board.hpp"
#include "pet/power.hpp"
#include "pet/ota.hpp"
#include "sdkconfig.h"
#include "pet/button.hpp"
#include "pet/model.hpp"
#include "pet/network.hpp"
#include "pet/ui.hpp"
#include "lvgl.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"
#include <new>
#include <memory>
#include <atomic>
namespace {
pet::Model model;pet::Button button,boot_button,power_button(3000);
std::atomic<bool> startup_ready{false};unsigned healthy_frames=0;bool startup_confirmed=false,startup_timeout_handled=false;
pet::BatteryStatus battery;pet::Millis battery_polled_at=0;bool battery_polled=false;
QueueHandle_t network_queue=nullptr;std::atomic<unsigned> dropped{0};
nvs_handle_t settings=0;bool have_settings=false,dirty=false;pet::Millis save_after=0;
void persist(){
 if(!have_settings)return;
 auto s=model.snapshot(pet::board_now());
 ESP_ERROR_CHECK_WITHOUT_ABORT(nvs_set_u32(settings,"focus",s.focus_minutes));
 ESP_ERROR_CHECK_WITHOUT_ABORT(nvs_set_u8(settings,"quiet",s.quiet));
 ESP_ERROR_CHECK_WITHOUT_ABORT(nvs_set_u8(settings,"brightness",s.brightness));
 ESP_ERROR_CHECK_WITHOUT_ABORT(nvs_set_u8(settings,"auto_dim",s.auto_dim));
 ESP_ERROR_CHECK_WITHOUT_ABORT(nvs_commit(settings));dirty=false;
}
void action(const pet::UiAction&a){
 using Type=pet::UiAction::Type;auto n=pet::board_now();auto before=model.snapshot(n);
 if(before.asleep){model.touch(n);return;}
 model.touch(n);
 switch(a.type){
 case Type::Touch:break;
 case Type::Preview:model.open_preview();break;
 case Type::Screen:model.set_screen(static_cast<pet::Screen>(a.value));break;
 case Type::Focus:model.set_focus_minutes(a.value);break;
 case Type::ToggleTimer:model.timer_toggle(n);break;
 case Type::ResetTimer:model.timer_reset();break;
 case Type::Ack:model.acknowledge();break;
 case Type::Notice:model.cycle_notice(a.value);break;
 case Type::Quiet:model.set_quiet(!before.quiet);break;
 case Type::Sleep:model.set_sleep(true);break;
 case Type::Brightness:model.set_brightness(a.value>0?uint8_t(a.value):(before.brightness<65?65:before.brightness<100?100:25));break;
 case Type::AutoDim:model.set_auto_dim(!before.auto_dim);break;
 }
 auto after=model.snapshot(n);
 if(after.focus_minutes!=before.focus_minutes||after.brightness!=before.brightness||after.quiet!=before.quiet||after.auto_dim!=before.auto_dim){dirty=true;save_after=n+500;}
}
void incoming(const pet::NetworkEvent&e){
 auto* copy=new(std::nothrow) pet::NetworkEvent(e);
 if(!copy){++dropped;return;}
 if(xQueueSend(network_queue,&copy,0)!=pdTRUE){delete copy;++dropped;}
}
void frame(lv_timer_t*){
 auto n=pet::board_now();pet::NetworkEvent* raw=nullptr;
 pet::board_poll_orientation(n);
 for(unsigned i=0;i<8&&xQueueReceive(network_queue,&raw,0)==pdTRUE;i++){
  std::unique_ptr<pet::NetworkEvent> e(raw);
  switch(e->kind){
   case pet::NetworkEvent::Kind::Notice:ESP_LOGI("pet.app","Notice received: id=%s",e->notice.id.c_str());model.push_notice(std::move(e->notice),n);break;
   case pet::NetworkEvent::Kind::Task:model.set_task(std::move(e->task));break;
   case pet::NetworkEvent::Kind::Connection:model.set_connection(e->wifi,e->mqtt);break;
  }
 }
 struct Key {pet::ButtonId id;pet::Button* input;};
 const Key keys[]={{pet::ButtonId::User,&button},{pet::ButtonId::Boot,&boot_button},{pet::ButtonId::Power,&power_button}};
 for(const auto& key:keys){
  if(auto g=key.input->update(pet::board_button_pressed(key.id),n)){
   ESP_LOGI("pet.app","Button %u gesture %u",unsigned(key.id),unsigned(*g));
   auto before=model.snapshot(n);
   if(model.hardware_gesture(key.id,*g,n)){
    persist();
    if(pet::power_off()){model.set_sleep(true);pet::board_set_display_sleep(true);return;}
    ESP_LOGE("pet.app","AXP2101 power-off failed");
    model.push_notice({"power-off:"+std::to_string(n),pet::EventType::Alert,"Не удалось выключить","Удерживай PWR 6 секунд",n+300000,true},n);
   }
   if(model.snapshot(n).quiet!=before.quiet){dirty=true;save_after=n+500;}
  }
 }
 model.tick(n);auto s=model.snapshot(n);
 if(!battery_polled||n-battery_polled_at>=5000){
  battery_polled=true;battery_polled_at=n;
  if(!pet::power_read_battery(battery))battery={};
 }
 s.battery=battery;
 pet::board_set_brightness(s.dimmed?uint8_t(8):s.brightness);pet::board_set_display_sleep(s.asleep);
 ui_render(s,n);if(dirty&&n>=save_after)persist();
 if(!startup_confirmed){
  if(startup_ready.load()&&(!CONFIG_PET_WIFI_SSID[0]||s.wifi)){
   if(++healthy_frames>=25){
    startup_confirmed=pet::ota_confirm_running();healthy_frames=0;
    if(!startup_confirmed)ESP_LOGE("pet.app","Unable to confirm OTA startup");
   }
  }else healthy_frames=0;
  if(!startup_confirmed&&!startup_timeout_handled&&n>=60000){startup_timeout_handled=true;pet::ota_boot_failed();}
 }
 if(auto count=dropped.exchange(0))ESP_LOGW("pet.app","Dropped %u network events: queue/memory limit",count);
}
}
extern "C" void app_main(){
 esp_err_t nvs=nvs_flash_init();
 if(nvs==ESP_ERR_NVS_NO_FREE_PAGES||nvs==ESP_ERR_NVS_NEW_VERSION_FOUND){ESP_ERROR_CHECK(nvs_flash_erase());nvs=nvs_flash_init();}
 if(nvs!=ESP_OK)pet::ota_boot_failed();
 ESP_ERROR_CHECK(nvs);
 have_settings=nvs_open("deskpet",NVS_READWRITE,&settings)==ESP_OK;
 if(have_settings){uint32_t f=25;uint8_t q=0,b=65,d=1;nvs_get_u32(settings,"focus",&f);nvs_get_u8(settings,"quiet",&q);nvs_get_u8(settings,"brightness",&b);nvs_get_u8(settings,"auto_dim",&d);model.set_auto_dim(d!=0);model.set_focus_minutes(f);model.set_quiet(q==1);model.set_brightness(b>=10&&b<=100?b:65);}
 network_queue=xQueueCreate(16,sizeof(pet::NetworkEvent*));if(!network_queue){ESP_LOGE("pet.app","No event queue");pet::ota_boot_failed();return;}
 if(!pet::board_init()){ESP_LOGE("pet.app","Board initialization failed");pet::ota_boot_failed();return;}
 pet::board_ui_lock();pet::ui_init(action);lv_timer_create(frame,40,nullptr);pet::board_ui_unlock();
 if(!pet::network_start(incoming)){ESP_LOGW("pet.app","Network unavailable; offline pet remains active");pet::ota_boot_failed();return;}
 if(CONFIG_PET_WIFI_SSID[0]&&!pet::ota_start()){ESP_LOGE("pet.app","OTA server startup failed");pet::ota_boot_failed();return;}
 startup_ready=true;
}
