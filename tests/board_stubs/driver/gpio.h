#pragma once
#include <cstdint>
#include "esp_err.h"
constexpr int GPIO_MODE_INPUT=0,GPIO_PULLUP_ENABLE=1,GPIO_NUM_0=0,GPIO_NUM_16=16,GPIO_NUM_18=18;
struct gpio_config_t {uint64_t pin_bit_mask;int mode,pull_up_en;};
esp_err_t gpio_config(const gpio_config_t*);
int gpio_get_level(int pin);
