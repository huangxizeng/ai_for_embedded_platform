# HarmonyOS toolchain
# Requires HarmonyOS SDK and NDK to be installed
# Set HARMONYOS_NDK to the NDK path
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(TARGET_PLATFORM "harmonyos" CACHE STRING "Target platform")

if(DEFINED ENV{HARMONYOS_NDK})
    set(HARMONYOS_NDK "$ENV{HARMONYOS_NDK}")
elseif(NOT DEFINED HARMONYOS_NDK)
    message(WARNING "HARMONYOS_NDK not set. Set it to the HarmonyOS NDK path.")
endif()

if(EXISTS "${HARMONYOS_NDK}")
    set(CMAKE_C_COMPILER "${HARMONYOS_NDK}/toolchains/llvm/prebuilt/windows-x86_64/bin/clang.exe")
    set(CMAKE_CXX_COMPILER "${HARMONYOS_NDK}/toolchains/llvm/prebuilt/windows-x86_64/bin/clang++.exe")
endif()
