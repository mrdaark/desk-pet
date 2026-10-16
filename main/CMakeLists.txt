idf_component_register(SRCS "app_main.cpp" INCLUDE_DIRS "." REQUIRES pet_core pet_board pet_ui pet_network pet_ota nvs_flash)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
