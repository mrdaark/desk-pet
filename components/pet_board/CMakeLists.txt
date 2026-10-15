idf_component_register(SRCS "board.cpp" "imu.cpp" INCLUDE_DIRS "include" REQUIRES pet_core waveshare__esp32_s3_touch_amoled_2_16 espressif__esp_lvgl_adapter esp_driver_gpio esp_driver_i2c esp_timer)
