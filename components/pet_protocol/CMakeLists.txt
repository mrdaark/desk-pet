idf_component_register(SRCS "protocol.cpp" "vendor/cJSON.c" INCLUDE_DIRS "include" PRIV_INCLUDE_DIRS "vendor" REQUIRES pet_core)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
target_compile_definitions(${COMPONENT_LIB} PRIVATE CJSON_NESTING_LIMIT=16)
