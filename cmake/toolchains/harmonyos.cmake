# HarmonyOS (OpenHarmony) Toolchain
# Uses Clang from DevEco Studio SDK

set(CMAKE_SYSTEM_NAME Linux)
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

set(CMAKE_SYSROOT "${OHOS_SYSROOT}")

# ARM Cortex-A flags with correct target
set(CMAKE_C_FLAGS_INIT "--target=arm-linux-ohos -mcpu=cortex-a53 -mfpu=neon-fp-armv8 -mfloat-abi=softfp -fno-builtin -ffunction-sections -fdata-sections -D__OHOS__")
set(CMAKE_CXX_FLAGS_INIT "--target=arm-linux-ohos -mcpu=cortex-a53 -mfpu=neon-fp-armv8 -mfloat-abi=softfp -fno-builtin -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti -D__OHOS__")
set(CMAKE_ASM_FLAGS_INIT "--target=arm-linux-ohos -mcpu=cortex-a53 -mfpu=neon-fp-armv8 -mfloat-abi=softfp -D__OHOS__")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-mcpu=cortex-a53 -mfpu=neon-fp-armv8 -mfloat-abi=softfp -specs=nosys.specs -specs=nano.specs -Wl,--gc-sections -D__OHOS__")
