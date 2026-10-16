#include "pet/network.hpp"
#include "pet/protocol.hpp"
#include "sdkconfig.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_netif_ip_addr.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "mqtt_client.h"
#include "esp_crt_bundle.h"
#include "esp_sntp.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include <atomic>
#include <cstring>
#include <ctime>
#include <algorithm>
namespace pet {
namespace {
const char* tag="pet.network";
void (*emit)(const NetworkEvent&)=nullptr;
esp_mqtt_client_handle_t client=nullptr;
esp_timer_handle_t retry_timer=nullptr;
EventGroupHandle_t connection=nullptr;
std::atomic<bool> wifi{false},mqtt{false};
unsigned retry_seconds=1;
std::string prefix,event_topic,task_topic,availability,fragment_topic;
bool fragment_retained=false;
MessageAssembler assembler;
Millis now(){return esp_timer_get_time()/1000;}
void status(){NetworkEvent e;e.wifi=wifi.load();e.mqtt=mqtt.load();emit(e);}
void retry(void*){ESP_ERROR_CHECK_WITHOUT_ABORT(esp_wifi_connect());}
void wifi_event(void*,esp_event_base_t base,int32_t id,void* data){
 if(base==WIFI_EVENT&&id==WIFI_EVENT_STA_START)esp_wifi_connect();
 if(base==WIFI_EVENT&&id==WIFI_EVENT_STA_DISCONNECTED){
  wifi=false;xEventGroupClearBits(connection,1);status();
  esp_timer_stop(retry_timer);esp_timer_start_once(retry_timer,uint64_t(retry_seconds)*1000000);
  retry_seconds=std::min(retry_seconds*2,60U);
 }
 if(base==IP_EVENT&&id==IP_EVENT_STA_GOT_IP){auto* event=static_cast<ip_event_got_ip_t*>(data);ESP_LOGI(tag,"IP address: " IPSTR,IP2STR(&event->ip_info.ip));wifi=true;retry_seconds=1;esp_timer_stop(retry_timer);xEventGroupSetBits(connection,1);status();}
}
void mqtt_event(void*,esp_event_base_t,int32_t id,void* data){
 auto* e=static_cast<esp_mqtt_event_handle_t>(data);
 if(id==MQTT_EVENT_CONNECTED){
  mqtt=true;status();esp_mqtt_client_subscribe(client,event_topic.c_str(),1);esp_mqtt_client_subscribe(client,task_topic.c_str(),1);
  esp_mqtt_client_publish(client,availability.c_str(),"online",0,1,true);
 }else if(id==MQTT_EVENT_DISCONNECTED){mqtt=false;assembler.reset();status();}
 else if(id==MQTT_EVENT_DATA){
  if(e->current_data_offset==0){fragment_topic.assign(e->topic,e->topic_len);fragment_retained=e->retain;assembler.reset();}
  if(fragment_retained)return;
  auto full=assembler.feed(e->current_data_offset,e->total_data_len,std::string_view(e->data,e->data_len));
  if(!full)return;
  NetworkEvent out;
  if(fragment_topic==event_topic){auto n=parse_notice(*full,now());if(!n){ESP_LOGW(tag,"Rejected event payload");return;}out.kind=NetworkEvent::Kind::Notice;out.notice=std::move(*n);}
  else if(fragment_topic==task_topic){auto t=parse_task(*full,now());if(!t){ESP_LOGW(tag,"Rejected task payload");return;}out.kind=NetworkEvent::Kind::Task;out.task=std::move(*t);}
  else return;
  emit(out);
 }
}
void mqtt_worker(void*){
 xEventGroupWaitBits(connection,1,pdFALSE,pdTRUE,portMAX_DELAY);
 bool tls=std::strncmp(CONFIG_PET_MQTT_URI,"mqtts://",8)==0;
 if(tls){
  esp_sntp_setoperatingmode(SNTP_OPMODE_POLL);esp_sntp_setservername(0,CONFIG_PET_SNTP_SERVER);esp_sntp_init();
  while(std::time(nullptr)<1735689600){vTaskDelay(pdMS_TO_TICKS(1000));}
 }
 esp_mqtt_client_config_t cfg={};
 cfg.broker.address.uri=CONFIG_PET_MQTT_URI;
 if(tls)cfg.broker.verification.crt_bundle_attach=esp_crt_bundle_attach;
 cfg.credentials.username=std::strlen(CONFIG_PET_MQTT_USER)?CONFIG_PET_MQTT_USER:nullptr;
 cfg.credentials.authentication.password=std::strlen(CONFIG_PET_MQTT_PASSWORD)?CONFIG_PET_MQTT_PASSWORD:nullptr;
 cfg.credentials.client_id=CONFIG_PET_DEVICE_ID;
 cfg.session.last_will.topic=availability.c_str();cfg.session.last_will.msg="offline";cfg.session.last_will.qos=1;cfg.session.last_will.retain=true;
 cfg.network.reconnect_timeout_ms=10000;cfg.network.timeout_ms=5000;cfg.buffer.size=1024;
 client=esp_mqtt_client_init(&cfg);
 if(client){esp_mqtt_client_register_event(client,MQTT_EVENT_ANY,mqtt_event,nullptr);ESP_ERROR_CHECK_WITHOUT_ABORT(esp_mqtt_client_start(client));}
 else ESP_LOGE(tag,"MQTT initialization failed");
 vTaskDelete(nullptr);
}
}
bool network_start(void (*sink)(const NetworkEvent&)){
 emit=sink;if(!sink)return false;
 std::string device=CONFIG_PET_DEVICE_ID;
 if(device.empty()||device.size()>48||device.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_")!=std::string::npos){ESP_LOGE(tag,"Invalid device ID");return false;}
 prefix="deskpet/"+device;event_topic=prefix+"/event";task_topic=prefix+"/task";availability=prefix+"/availability";
 if(!std::strlen(CONFIG_PET_WIFI_SSID)){status();return true;}
 if(std::strlen(CONFIG_PET_WIFI_SSID)>32||std::strlen(CONFIG_PET_WIFI_PASSWORD)>63)return false;
 bool use_mqtt=std::strlen(CONFIG_PET_MQTT_URI)>0;
 if(use_mqtt&&std::strncmp(CONFIG_PET_MQTT_URI,"mqtt://",7)&&std::strncmp(CONFIG_PET_MQTT_URI,"mqtts://",8))return false;
 connection=xEventGroupCreate();if(!connection)return false;
 ESP_ERROR_CHECK(esp_netif_init());ESP_ERROR_CHECK(esp_event_loop_create_default());
 if(!esp_netif_create_default_wifi_sta())return false;
 wifi_init_config_t init=WIFI_INIT_CONFIG_DEFAULT();ESP_ERROR_CHECK(esp_wifi_init(&init));
 ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
 esp_timer_create_args_t args={};args.callback=retry;args.name="wifi_retry";ESP_ERROR_CHECK(esp_timer_create(&args,&retry_timer));
 ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT,ESP_EVENT_ANY_ID,wifi_event,nullptr));
 ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT,IP_EVENT_STA_GOT_IP,wifi_event,nullptr));
 wifi_config_t cfg={};std::memcpy(cfg.sta.ssid,CONFIG_PET_WIFI_SSID,std::strlen(CONFIG_PET_WIFI_SSID));std::memcpy(cfg.sta.password,CONFIG_PET_WIFI_PASSWORD,std::strlen(CONFIG_PET_WIFI_PASSWORD));
 ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA,&cfg));ESP_ERROR_CHECK(esp_wifi_start());
 if(use_mqtt&&xTaskCreate(mqtt_worker,"pet_mqtt_init",6144,nullptr,4,nullptr)!=pdPASS)return false;
 return true;
}
}
