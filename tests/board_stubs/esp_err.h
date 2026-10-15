#pragma once
#include <stdexcept>
using esp_err_t = int;
constexpr int ESP_OK=0;
#define ESP_ERROR_CHECK(expr) do { if ((expr)!=ESP_OK) throw std::runtime_error("ESP_ERROR_CHECK"); } while(0)
#define ESP_ERROR_CHECK_WITHOUT_ABORT(expr) do { (void)(expr); } while(0)
