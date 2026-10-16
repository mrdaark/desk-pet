#include "pet/ota.hpp"
#include "sdkconfig.h"
#include "esp_ota_ops.h"
#include "esp_http_server.h"
#include "esp_image_format.h"
#include "esp_app_desc.h"
#include "esp_timer.h"
#include "esp_system.h"
#include "esp_log.h"
#include <algorithm>
#include <array>
#include <cstring>
#include <string>
#ifdef PET_OTA_ENV_FILE
#include "pet_ota_env.h"
#endif
#ifndef PET_OTA_BUILD_TOKEN
#define PET_OTA_BUILD_TOKEN CONFIG_PET_OTA_TOKEN
#endif

namespace pet {
namespace {
bool pending();
#if CONFIG_PET_OTA_ENABLE
httpd_handle_t server=nullptr;
esp_timer_handle_t restart_timer=nullptr;
bool reboot_pending=false;
constexpr size_t prefix_size=sizeof(esp_image_header_t)+sizeof(esp_image_segment_header_t)+sizeof(esp_app_desc_t);
esp_err_t reject(httpd_req_t* req,const char* status,const char* message){
 httpd_resp_set_status(req,status);httpd_resp_set_type(req,"text/plain");
 httpd_resp_set_hdr(req,"Connection","close");httpd_resp_send(req,message,-1);
 // Close the connection: an unread POST body must never become another request.
 return ESP_FAIL;
}
bool authorized(httpd_req_t* req){
 char header[136]={};
 size_t size=httpd_req_get_hdr_value_len(req,"Authorization");
 if(!size||size>=sizeof(header)||httpd_req_get_hdr_value_str(req,"Authorization",header,sizeof(header))!=ESP_OK)return false;
 std::string expected=std::string("Bearer ")+PET_OTA_BUILD_TOKEN;
 if(size!=expected.size())return false;
 unsigned difference=0;for(size_t i=0;i<size;i++)difference|=unsigned(static_cast<unsigned char>(header[i])^static_cast<unsigned char>(expected[i]));
 return difference==0;
}
esp_err_t upload(httpd_req_t* req){
 if(!authorized(req)){httpd_resp_set_hdr(req,"WWW-Authenticate","Bearer realm=\"desk-pet\"");return reject(req,"401 Unauthorized","Invalid OTA token\n");}
 if(reboot_pending)return reject(req,"409 Conflict","Update accepted; reboot pending\n");
 if(pending())return reject(req,"409 Conflict","Current firmware startup verification is still pending\n");
 if(!req->content_len)return reject(req,"411 Length Required","Send a binary body with Content-Length\n");
 const auto* target=esp_ota_get_next_update_partition(nullptr);
 if(!target||target==esp_ota_get_running_partition())return reject(req,"409 Conflict","No inactive OTA slot; install OTA partition table over USB first\n");
 if(req->content_len>target->size)return reject(req,"413 Content Too Large","Image exceeds OTA slot\n");
 if(req->content_len<prefix_size)return reject(req,"400 Bad Request","Image is too short\n");
 const int64_t deadline=esp_timer_get_time()+180000000;
 bool timed_out=false;
 auto receive=[&](char* data,size_t count){
  unsigned timeouts=0;size_t done=0;
  while(done<count){
   if(esp_timer_get_time()>=deadline){timed_out=true;return false;}
   int n=httpd_req_recv(req,data+done,count-done);
   if(n==HTTPD_SOCK_ERR_TIMEOUT){if(++timeouts<3)continue;timed_out=true;return false;}
   if(n<=0)return false;
   done+=size_t(n);timeouts=0;
  }
  return true;
 };
 auto receive_error=[&](){return reject(req,timed_out?"408 Request Timeout":"400 Bad Request","Incomplete upload; current firmware unchanged\n");};
 std::array<char,prefix_size> prefix{};
 if(!receive(prefix.data(),prefix.size()))return receive_error();
 esp_app_desc_t descriptor{};
 std::memcpy(&descriptor,prefix.data()+sizeof(esp_image_header_t)+sizeof(esp_image_segment_header_t),sizeof(descriptor));
 if(static_cast<unsigned char>(prefix[0])!=0xe9||descriptor.magic_word!=ESP_APP_DESC_MAGIC_WORD||
    std::strncmp(descriptor.project_name,esp_app_get_description()->project_name,sizeof(descriptor.project_name))!=0)
  return reject(req,"400 Bad Request","Expected desk_pet.bin application image, not a merged image or another project\n");
 esp_ota_handle_t handle=0;
 if(esp_ota_begin(target,req->content_len,&handle)!=ESP_OK)return reject(req,"500 Internal Server Error","Unable to begin OTA\n");
 if(esp_ota_write(handle,prefix.data(),prefix.size())!=ESP_OK){esp_ota_abort(handle);return reject(req,"400 Bad Request","Invalid application header or flash write failed\n");}
 size_t remaining=req->content_len-prefix.size();std::array<char,2048> buffer{};
 while(remaining){
  size_t count=std::min(remaining,buffer.size());
  if(!receive(buffer.data(),count)){esp_ota_abort(handle);return receive_error();}
  if(esp_ota_write(handle,buffer.data(),count)!=ESP_OK){esp_ota_abort(handle);return reject(req,"500 Internal Server Error","OTA flash write failed\n");}
  remaining-=count;
 }
 // esp_ota_end validates the image/checksum/chip and frees the handle even on error.
 if(esp_ota_end(handle)!=ESP_OK)return reject(req,"400 Bad Request","Firmware image validation failed; boot slot unchanged\n");
 if(esp_ota_set_boot_partition(target)!=ESP_OK)return reject(req,"500 Internal Server Error","Unable to select OTA boot slot\n");
 reboot_pending=true;
 if(esp_timer_start_once(restart_timer,1500000)!=ESP_OK)return reject(req,"500 Internal Server Error","Firmware accepted; restart device manually\n");
 ESP_LOGI("pet.ota","Image accepted; restarting into %s",target->label);
 httpd_resp_set_status(req,"200 OK");httpd_resp_set_type(req,"application/json");
 httpd_resp_set_hdr(req,"Connection","close");
 return httpd_resp_send(req,"{\"ok\":true,\"rebooting\":true}\n",-1);
}
#endif
bool pending(){
 auto* partition=esp_ota_get_running_partition();esp_ota_img_states_t state{};
 return partition&&esp_ota_get_state_partition(partition,&state)==ESP_OK&&state==ESP_OTA_IMG_PENDING_VERIFY;
}
}
bool ota_start(){
#if CONFIG_PET_OTA_ENABLE
 if(server)return true;
 const std::string token=PET_OTA_BUILD_TOKEN;
 if(token.empty()){ESP_LOGW("pet.ota","HTTP OTA disabled: token is empty");return true;}
 if(token.size()<32||token.size()>128||token.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_")!=std::string::npos){ESP_LOGE("pet.ota","OTA token must be 32..128 URL-safe characters");return false;}
 esp_timer_create_args_t args={};args.callback=[](void*){esp_restart();};args.name="ota_restart";
 if(esp_timer_create(&args,&restart_timer)!=ESP_OK)return false;
 httpd_config_t config=HTTPD_DEFAULT_CONFIG();config.server_port=80;config.stack_size=8192;
 config.max_open_sockets=2;config.lru_purge_enable=true;config.recv_wait_timeout=3;config.send_wait_timeout=3;
 if(httpd_start(&server,&config)!=ESP_OK){server=nullptr;esp_timer_delete(restart_timer);restart_timer=nullptr;return false;}
 httpd_uri_t uri={};uri.uri="/ota";uri.method=HTTP_POST;uri.handler=upload;
 if(httpd_register_uri_handler(server,&uri)!=ESP_OK){httpd_stop(server);server=nullptr;esp_timer_delete(restart_timer);restart_timer=nullptr;return false;}
 ESP_LOGI("pet.ota","HTTP OTA ready on port 80: POST /ota");
#endif
 return true;
}
bool ota_confirm_running(){
 if(!pending())return true;
 if(esp_ota_mark_app_valid_cancel_rollback()!=ESP_OK)return false;
 ESP_LOGI("pet.ota","OTA startup confirmed");return true;
}
void ota_boot_failed(){
 if(pending()){ESP_LOGE("pet.ota","Startup failed; rolling back");esp_ota_mark_app_invalid_rollback_and_reboot();}
}
}
