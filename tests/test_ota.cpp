#include "pet/ota.hpp"
#include "sdkconfig.h"
#include "esp_http_server.h"
#include "esp_ota_ops.h"
#include "esp_app_desc.h"
#include "esp_image_format.h"
#include "esp_timer.h"
#include <cassert>
#include <cstring>
#include <iostream>
#ifdef PET_OTA_ENV_FILE
#include "pet_ota_env.h"
#endif
#ifndef PET_OTA_BUILD_TOKEN
#define PET_OTA_BUILD_TOKEN CONFIG_PET_OTA_TOKEN
#endif
static esp_err_t(*handler)(httpd_req_t*)=nullptr;
static esp_partition_t running{4096,"ota_0"},target{4096,"ota_1"};
static esp_app_desc_t app{};
static int begins=0,aborts=0,ends=0,boots=0,confirmed=0,rollbacks=0,restarts=0,timers=0;
static bool end_fail=false,write_fail=false,boot_fail=false,confirm_fail=false,begin_fail=false;
static esp_ota_img_states_t state=ESP_OTA_IMG_VALID;
static std::string written;
static void(*restart_callback)(void*)=nullptr;
const esp_app_desc_t* esp_app_get_description(){return &app;}
const esp_partition_t* esp_ota_get_running_partition(){return &running;}
const esp_partition_t* esp_ota_get_next_update_partition(const esp_partition_t*){return &target;}
esp_err_t esp_ota_get_state_partition(const esp_partition_t*,esp_ota_img_states_t*s){*s=state;return ESP_OK;}
esp_err_t esp_ota_mark_app_valid_cancel_rollback(){++confirmed;return confirm_fail?ESP_FAIL:ESP_OK;}
esp_err_t esp_ota_mark_app_invalid_rollback_and_reboot(){++rollbacks;return ESP_OK;}
esp_err_t esp_ota_begin(const esp_partition_t*p,size_t n,esp_ota_handle_t*h){assert(p==&target&&n<=p->size);++begins;if(begin_fail)return ESP_FAIL;written.clear();*h=1;return ESP_OK;}
esp_err_t esp_ota_write(esp_ota_handle_t,const void*p,size_t n){if(write_fail)return ESP_FAIL;written.append(static_cast<const char*>(p),n);return ESP_OK;}
esp_err_t esp_ota_end(esp_ota_handle_t){++ends;return end_fail?ESP_FAIL:ESP_OK;}
esp_err_t esp_ota_abort(esp_ota_handle_t){++aborts;return ESP_OK;}
esp_err_t esp_ota_set_boot_partition(const esp_partition_t*p){assert(p==&target);if(boot_fail)return ESP_FAIL;++boots;return ESP_OK;}
esp_err_t esp_timer_create(const esp_timer_create_args_t*a,esp_timer_handle_t*h){restart_callback=a->callback;*h=reinterpret_cast<void*>(1);return ESP_OK;}
esp_err_t esp_timer_start_once(esp_timer_handle_t,uint64_t delay){assert(delay>=1000000);++timers;return ESP_OK;}
esp_err_t esp_timer_delete(esp_timer_handle_t){return ESP_OK;}
int64_t esp_timer_get_time(){return 1000000;}
void esp_restart(){++restarts;}
esp_err_t httpd_start(httpd_handle_t*h,const httpd_config_t*c){assert(c->server_port==80&&c->stack_size>=8192&&c->recv_wait_timeout<=5);*h=reinterpret_cast<void*>(2);return ESP_OK;}
esp_err_t httpd_stop(httpd_handle_t){return ESP_OK;}
esp_err_t httpd_register_uri_handler(httpd_handle_t,const httpd_uri_t*u){assert(std::string(u->uri)=="/ota"&&u->method==HTTP_POST);handler=u->handler;return ESP_OK;}
size_t httpd_req_get_hdr_value_len(httpd_req_t*r,const char*){return r->auth.size();}
esp_err_t httpd_req_get_hdr_value_str(httpd_req_t*r,const char*,char*p,size_t n){if(n<=r->auth.size())return ESP_FAIL;std::strcpy(p,r->auth.c_str());return ESP_OK;}
int httpd_req_recv(httpd_req_t*r,char*p,size_t n){
 if(r->offset>=r->fail_at)return r->timeout?HTTPD_SOCK_ERR_TIMEOUT:0;
 n=std::min(n,std::min(size_t(37),r->body.size()-r->offset)); // Deliberately fragmented prefix.
 std::memcpy(p,r->body.data()+r->offset,n);r->offset+=n;return int(n);
}
esp_err_t httpd_resp_set_status(httpd_req_t*r,const char*s){r->status=s;return ESP_OK;}
esp_err_t httpd_resp_set_type(httpd_req_t*,const char*){return ESP_OK;}
esp_err_t httpd_resp_set_hdr(httpd_req_t*,const char*,const char*){return ESP_OK;}
esp_err_t httpd_resp_send(httpd_req_t*r,const char*s,int){r->response=s;return ESP_OK;}
static httpd_req_t request(){
 httpd_req_t r;r.auth=std::string("Bearer ")+PET_OTA_BUILD_TOKEN;
 r.body.resize(sizeof(esp_image_header_t)+sizeof(esp_image_segment_header_t)+sizeof(esp_app_desc_t)+128,'x');
 r.body[0]=char(0xe9);esp_app_desc_t desc=app;desc.magic_word=ESP_APP_DESC_MAGIC_WORD;
 std::memcpy(r.body.data()+sizeof(esp_image_header_t)+sizeof(esp_image_segment_header_t),&desc,sizeof(desc));
 r.content_len=r.body.size();return r;
}
int main(){
 if(!CONFIG_PET_OTA_ENABLE||std::string(PET_OTA_BUILD_TOKEN).empty()){
  assert(pet::ota_start());assert(!handler);std::cout<<"ota: endpoint disabled without opt-in/token\n";return 0;
 }
 if(std::string(PET_OTA_BUILD_TOKEN).size()<32){
  assert(!pet::ota_start());assert(!handler);std::cout<<"ota: weak token rejected\n";return 0;
 }
 std::strcpy(app.project_name,"desk_pet");assert(pet::ota_start());assert(handler);
 auto r=request();r.auth="Bearer wrong";assert(handler(&r)==ESP_FAIL);assert(r.status=="401 Unauthorized"&&begins==0);
 r=request();r.auth=std::string(4096,'x');handler(&r);assert(r.status=="401 Unauthorized"&&begins==0);
 state=ESP_OTA_IMG_PENDING_VERIFY;r=request();handler(&r);assert(r.status=="409 Conflict"&&begins==0);state=ESP_OTA_IMG_VALID;
 r=request();r.content_len=0;handler(&r);assert(r.status=="411 Length Required"&&begins==0);
 r=request();r.content_len=target.size+1;handler(&r);assert(r.status=="413 Content Too Large"&&begins==0);
 r=request();r.body[32]=0;handler(&r);assert(r.status=="400 Bad Request"&&begins==0); // No app descriptor: e.g. merged image.
 r=request();r.body[80]='X';handler(&r);assert(r.status=="400 Bad Request"&&begins==0); // Different project.
 begin_fail=true;r=request();handler(&r);assert(r.status=="500 Internal Server Error"&&aborts==0&&boots==0);begin_fail=false;
 r=request();r.fail_at=300;handler(&r);assert(aborts==1&&boots==0&&timers==0);
 r=request();r.fail_at=300;r.timeout=true;handler(&r);assert(r.status=="408 Request Timeout"&&aborts==2&&boots==0);
 write_fail=true;r=request();handler(&r);assert(aborts==3&&boots==0);write_fail=false;
 end_fail=true;r=request();handler(&r);assert(r.status=="400 Bad Request"&&aborts==3&&boots==0);end_fail=false;
 boot_fail=true;r=request();handler(&r);assert(r.status=="500 Internal Server Error"&&boots==0);boot_fail=false;
 state=ESP_OTA_IMG_PENDING_VERIFY;
 assert(pet::ota_confirm_running());assert(confirmed==1);
 confirm_fail=true;assert(!pet::ota_confirm_running());confirm_fail=false;
 pet::ota_boot_failed();assert(rollbacks==1);
 state=ESP_OTA_IMG_VALID;pet::ota_boot_failed();assert(rollbacks==1);
 r=request();assert(handler(&r)==ESP_OK);assert(r.status=="200 OK"&&written==r.body&&boots==1&&timers==1&&restarts==0);
 auto second=request();handler(&second);assert(second.status=="409 Conflict"&&boots==1);
 restart_callback(nullptr);assert(restarts==1);
 std::cout<<"ota: auth, fragmented upload, invalid image, disconnect, rollback and restart passed\n";
}
