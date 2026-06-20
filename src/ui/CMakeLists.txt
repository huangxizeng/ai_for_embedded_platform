set(UI_SOURCES
    ui_core.c
    ui_pages.c
    lvgl_tick.c
    ui_lvgl.c
)

# Platform-specific display and input drivers
if(TARGET_PLATFORM STREQUAL "linux")
    list(APPEND UI_SOURCES drivers/display_linux.c drivers/input_linux.c)
elseif(TARGET_PLATFORM STREQUAL "stm32")
    list(APPEND UI_SOURCES drivers/display_stm32.c drivers/input_stm32.c)
elseif(TARGET_PLATFORM STREQUAL "esp32")
    list(APPEND UI_SOURCES drivers/display_esp32.c drivers/input_esp32.c)
elseif(TARGET_PLATFORM STREQUAL "windows")
    list(APPEND UI_SOURCES drivers/display_windows.c drivers/input_windows.c)
elseif(TARGET_PLATFORM STREQUAL "harmonyos")
    list(APPEND UI_SOURCES drivers/display_stm32.c drivers/input_stm32.c)
endif()

# LVGL integration
set(LVGL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/lvgl")
if(EXISTS "${LVGL_DIR}/CMakeLists.txt")
    message(STATUS "LVGL found at ${LVGL_DIR}, building with LVGL support")
    add_definitions(-DLVGL_ENABLED=1)

    # LVGL v9: point to lv_conf.h in the parent directory
    set(LV_BUILD_CONF_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party" CACHE PATH "LVGL conf dir")
    set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
    set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

    add_subdirectory(${LVGL_DIR} ${CMAKE_BINARY_DIR}/lvgl)
    if(TARGET lvgl)
        target_compile_options(lvgl PRIVATE -Wno-error)
    endif()
else()
    message(STATUS "LVGL not found, building UI module without LVGL (stub mode)")
    add_definitions(-DLVGL_ENABLED=0)
    list(APPEND UI_SOURCES ui_lvgl_stub.c)
endif()

add_library(ui STATIC ${UI_SOURCES})
target_include_directories(ui PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(ui PUBLIC core hal)

if(TARGET lvgl)
    target_link_libraries(ui PUBLIC lvgl)
endif()
