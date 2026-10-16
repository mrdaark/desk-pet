#pragma once
#include <cstddef>
#include <string>
#include "esp_err.h"
constexpr int HTTP_POST=1,HTTPD_SOCK_ERR_TIMEOUT=-3;
struct httpd_req_t {size_t content_len=0;std::string auth,body,status,response;size_t offset=0,fail_at=999999;bool timeout=false;};
using httpd_handle_t=void*;
struct httpd_uri_t {const char* uri;int method;esp_err_t(*handler)(httpd_req_t*);void* user_ctx;};
struct httpd_config_t {unsigned server_port,stack_size,max_open_sockets,recv_wait_timeout,send_wait_timeout;bool lru_purge_enable;};
// Like ESP-IDF, this macro expands to a heterogeneous braced initializer.
// A typed-return helper incorrectly lets `auto config = ...` compile in tests.
#define HTTPD_DEFAULT_CONFIG() {80U, 4096U, 7U, 5U, 5U, false}
esp_err_t httpd_start(httpd_handle_t*,const httpd_config_t*);
esp_err_t httpd_stop(httpd_handle_t);
esp_err_t httpd_register_uri_handler(httpd_handle_t,const httpd_uri_t*);
size_t httpd_req_get_hdr_value_len(httpd_req_t*,const char*);
esp_err_t httpd_req_get_hdr_value_str(httpd_req_t*,const char*,char*,size_t);
int httpd_req_recv(httpd_req_t*,char*,size_t);
esp_err_t httpd_resp_set_status(httpd_req_t*,const char*);
esp_err_t httpd_resp_set_type(httpd_req_t*,const char*);
esp_err_t httpd_resp_set_hdr(httpd_req_t*,const char*,const char*);
esp_err_t httpd_resp_send(httpd_req_t*,const char*,int);
