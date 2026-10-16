idf_component_register(SRCS "ota.cpp" INCLUDE_DIRS "include"
    REQUIRES app_update esp_http_server esp_timer esp_system esp_app_format bootloader_support)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
