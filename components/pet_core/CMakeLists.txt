idf_component_register(SRCS "timer.cpp" "button.cpp" "model.cpp" "orientation.cpp" INCLUDE_DIRS "include")
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
