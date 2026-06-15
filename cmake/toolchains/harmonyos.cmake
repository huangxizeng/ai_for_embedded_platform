# HarmonyOS (OpenHarmony) Toolchain
# Uses Clang from DevEco Studio SDK

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(TARGET_PLATFORM "harmonyos" CACHE STRING "Target platform")

# DevEco Studio SDK paths
set(OHOS_SDK "D:/DevEco Studio/sdk/default/openharmony")
set(OHOS_LLVM "${OHOS_SDK}/native/llvm")
set(OHOS_SYSROOT "${OHOS_SDK}/native/sysroot")

set(CMAKE_C_COMPILER "${OHOS_LLVM}/bin/clang.exe")
set(CMAKE_CXX_COMPILER "${OHOS_LLVM}/bin/clang++.exe")
set(CMAKE_ASM_COMPILER "${OHOS_LLVM}/bin/clang.exe")

# Use correct target triple: arm-linux-ohos (not arm-none-ohos)
set(CMAKE_SYSROOT "${OHOS_SYSROOT}")

# ARM Cortex-M4 flags with correct target
set(CMAKE_C_FLAGS_INIT "--target=arm-linux-ohos -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16 -fno-builtin -ffunction-sections -fdata-sections -D__OHOS__")
set(CMAKE_CXX_FLAGS_INIT "--target=arm-linux-ohos -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16 -fno-builtin -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti -D__OHOS__")
set(CMAKE_ASM_FLAGS_INIT "--target=arm-linux-ohos -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16 -D__OHOS__")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16 -specs=nosys.specs -specs=nano.specs -Wl,--gc-sections -D__OHOS__")
