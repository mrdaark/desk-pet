idf_component_register(SRCS "ota.cpp" INCLUDE_DIRS "include"
    REQUIRES app_update esp_http_server esp_timer esp_system esp_app_format bootloader_support)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)

if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    idf_build_get_property(project_dir PROJECT_DIR)
    idf_build_get_property(python PYTHON)
    # Track creation/removal as well as edits, including ordinary idf.py build.
    file(GLOB ota_env_file CONFIGURE_DEPENDS "${project_dir}/.env")
    set(ota_env_header "${CMAKE_CURRENT_BINARY_DIR}/pet_ota_env.h")
    if(CONFIG_PET_OTA_ENABLE AND ota_env_file)
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
            "${project_dir}/.env" "${project_dir}/tools/ota_env.py")
        execute_process(
            COMMAND "${python}" "${project_dir}/tools/ota_env.py"
                --env "${project_dir}/.env" --header "${ota_env_header}"
            RESULT_VARIABLE ota_env_result ERROR_VARIABLE ota_env_error)
        if(NOT ota_env_result EQUAL 0)
            message(FATAL_ERROR "Invalid OTA .env configuration: ${ota_env_error}")
        endif()
        target_compile_definitions(${COMPONENT_LIB} PRIVATE PET_OTA_ENV_FILE=1)
    else()
        file(REMOVE "${ota_env_header}")
    endif()
    target_include_directories(${COMPONENT_LIB} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
endif()
