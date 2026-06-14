# STM32 ARM GCC Toolchain
# Requires: arm-none-eabi-gcc installed and in PATH
# Download: https://developer.arm.com/downloads/-/gnu-rm

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(TARGET_PLATFORM "stm32" CACHE STRING "Target platform")

# Find the compiler
find_program(ARM_GCC arm-none-eabi-gcc)
if(NOT ARM_GCC)
    message(FATAL_ERROR
        "arm-none-eabi-gcc not found!\n"
        "Please install ARM GCC toolchain:\n"
        "  1. Download from: https://developer.arm.com/downloads/-/gnu-rm\n"
        "  2. Extract to C:\\arm-none-eabi-gcc\n"
        "  3. Add C:\\arm-none-eabi-gcc\\bin to PATH\n"
        "  4. Restart terminal and retry"
    )
endif()

set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_CXX_COMPILER arm-none-eabi-g++)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)
set(CMAKE_OBJCOPY arm-none-eabi-objcopy)
set(CMAKE_SIZE arm-none-eabi-size)

set(CMAKE_C_FLAGS_INIT "-mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16 -fno-builtin")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-specs=nosys.specs -specs=nano.specs -Wl,--gc-sections")
