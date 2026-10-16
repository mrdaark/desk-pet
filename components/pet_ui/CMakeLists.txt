set(character_source "robot.cpp")
set(character_assets "")
if(CONFIG_PET_CHARACTER_IMP)
    set(character_source "imp.cpp")
    set(character_assets "assets/imp_frames.bin")
endif()
idf_component_register(SRCS "ui.cpp" "status.cpp" "${character_source}" "fonts/pet_font.c"
    INCLUDE_DIRS "include" REQUIRES pet_core lvgl__lvgl
    EMBED_FILES ${character_assets})
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
