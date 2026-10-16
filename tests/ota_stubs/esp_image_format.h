#pragma once
#include <cstdint>
struct esp_image_header_t {uint8_t magic;uint8_t rest[23];};
struct esp_image_segment_header_t {uint32_t address,size;};
