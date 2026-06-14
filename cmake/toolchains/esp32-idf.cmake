# ESP32 ESP-IDF Toolchain
# Requires: ESP-IDF installed with IDF_PATH environment variable
# Download: https://github.com/espressif/esp-idf

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR xtensa)
set(TARGET_PLATFORM "esp32" CACHE STRING "Target platform")

# Check for IDF_PATH
if(DEFINED ENV{IDF_PATH})
    set(IDF_PATH "$ENV{IDF_PATH}")
    if(EXISTS "${IDF_PATH}/tools/cmake/toolchain-esp32.cmake")
        set(CMAKE_TOOLCHAIN_FILE "${IDF_PATH}/tools/cmake/toolchain-esp32.cmake")
        message(STATUS "Using ESP-IDF toolchain from: ${IDF_PATH}")
    else()
        message(FATAL_ERROR
            "ESP-IDF toolchain not found at: ${IDF_PATH}\n"
            "Please run: ${IDF_PATH}/install.bat"
        )
    endif()
else()
    message(FATAL_ERROR
        "IDF_PATH not set!\n"
        "Please install ESP-IDF:\n"
        "  1. Clone: git clone https://github.com/espressif/esp-idf.git -b v5.2\n"
        "  2. Run: cd esp-idf && ./install.bat\n"
        "  3. Set IDF_PATH to the esp-idf directory\n"
        "  4. Restart terminal and retry"
    )
endif()
