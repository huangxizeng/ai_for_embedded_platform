# ESP32 Toolchain (Xtensa GCC)
# Version: 13.2.0 (crosstool-NG)

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR xtensa)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(TARGET_PLATFORM "esp32" CACHE STRING "Target platform")

# ESP-IDF tools path
set(ESP_TOOLS "D:/Espressif/tools/xtensa-esp-elf/esp-13.2.0_20230928/xtensa-esp-elf/bin")

set(CMAKE_C_COMPILER "${ESP_TOOLS}/xtensa-esp32-elf-gcc.exe")
set(CMAKE_CXX_COMPILER "${ESP_TOOLS}/xtensa-esp32-elf-g++.exe")
set(CMAKE_ASM_COMPILER "${ESP_TOOLS}/xtensa-esp32-elf-gcc.exe")
set(CMAKE_OBJCOPY "${ESP_TOOLS}/xtensa-esp32-elf-objcopy.exe")
set(CMAKE_SIZE "${ESP_TOOLS}/xtensa-esp32-elf-size.exe")

# ESP32 Xtensa LX6 flags
set(CMAKE_C_FLAGS_INIT "-mlongcalls -mtext-section-literals -ffunction-sections -fdata-sections -D__ESP32__")
set(CMAKE_CXX_FLAGS_INIT "-mlongcalls -mtext-section-literals -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti -D__ESP32__")
set(CMAKE_ASM_FLAGS_INIT "-mlongcalls -mtext-section-literals -D__ESP32__")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-Wl,--gc-sections -Wl,--start-group -lc -lm -lnosys -Wl,--end-group -D__ESP32__")
