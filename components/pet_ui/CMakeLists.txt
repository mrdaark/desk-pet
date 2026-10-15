idf_component_register(SRCS "ui.cpp" "robot.cpp" "fonts/pet_font.c" INCLUDE_DIRS "include" REQUIRES pet_core lvgl__lvgl)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
