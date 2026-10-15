idf_component_register(SRCS "network.cpp" INCLUDE_DIRS "include" REQUIRES pet_protocol esp_wifi esp_event esp_netif mqtt esp_timer lwip mbedtls)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
