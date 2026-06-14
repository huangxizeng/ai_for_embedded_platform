cmake_minimum_required(VERSION 3.16)
project(embedded_platform C)

set(CMAKE_C_STANDARD 11)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# =============================================================================
# Load module configuration
# =============================================================================
include(${CMAKE_CURRENT_SOURCE_DIR}/modules.cmake)

# =============================================================================
# Platform definitions
# =============================================================================
if(TARGET_PLATFORM STREQUAL "linux")
    add_definitions(-DPLATFORM_LINUX=1)
elseif(TARGET_PLATFORM STREQUAL "stm32")
    add_definitions(-DPLATFORM_STM32=1 -DSTM32F4xx)
    add_compile_options(-Werror)
elseif(TARGET_PLATFORM STREQUAL "esp32")
    add_definitions(-DPLATFORM_ESP32=1)
    add_compile_options(-Werror)
elseif(TARGET_PLATFORM STREQUAL "windows")
    add_definitions(-DPLATFORM_WINDOWS=1)
elseif(TARGET_PLATFORM STREQUAL "harmonyos")
    add_definitions(-DPLATFORM_HARMONYOS=1)
    add_compile_options(-Werror)
endif()

# Compiler flags (MSVC-compatible for Windows)
if(MSVC)
    add_compile_options(/W3)
else()
    add_compile_options(-Wall -Wextra -Wno-unused-parameter)
endif()

# =============================================================================
# Module compile definitions (passed to C preprocessor)
# =============================================================================
if(MODULE_ALERT)
    add_definitions(-DMODULE_ALERT=1)
endif()
if(MODULE_STORAGE)
    add_definitions(-DMODULE_STORAGE=1)
endif()
if(MODULE_COMM)
    add_definitions(-DMODULE_COMM=1)
endif()
if(MODULE_PROTOCOL)
    add_definitions(-DMODULE_PROTOCOL=1)
endif()
if(MODULE_DEVICE)
    add_definitions(-DMODULE_DEVICE=1)
endif()
if(MODULE_UI_LVGL)
    add_definitions(-DMODULE_UI_LVGL=1)
endif()

# =============================================================================
# Build modules based on configuration
# =============================================================================
if(MODULE_CORE)
    add_subdirectory(src/core)
endif()

if(MODULE_HAL)
    add_subdirectory(src/hal)
endif()

if(MODULE_ALERT)
    add_subdirectory(src/alert)
endif()

if(MODULE_STORAGE)
    add_subdirectory(src/storage)
endif()

if(MODULE_COMM)
    add_subdirectory(src/comm)
endif()

if(MODULE_PROTOCOL)
    add_subdirectory(src/protocol)
endif()

if(MODULE_DEVICE)
    add_subdirectory(src/device)
endif()

if(MODULE_UI_LVGL)
    add_subdirectory(src/ui)
endif()

add_subdirectory(src/app)

# =============================================================================
# Tests (Linux only)
# =============================================================================
if(BUILD_TESTS AND TARGET_PLATFORM STREQUAL "linux")
    enable_testing()
    add_subdirectory(tests)
endif()
