# Embedded Platform

跨平台嵌入式系统框架，支持 Windows、Linux、STM32、ESP32、HarmonyOS。

## 模块

| 模块 | 功能 |
|------|------|
| core | 事件总线、日志、配置、模块管理 |
| hal | 硬件抽象层（GPIO/UART/Flash/Timer/Network/BLE/WiFi） |
| comm | 通信层（UART/BLE/DIO） |
| protocol | 协议层（Modbus RTU/TCP、HTTP、TCP、UDP） |
| device | 设备管理与状态机 |
| alert | 告警系统 |
| storage | KV 存储 + Flash 后端 |
| ui | LVGL UI（自适应布局，可配置设置页面） |

## 构建

```bash
# Windows (MinGW)
mkdir build_win && cd build_win
cmake .. -DTARGET_PLATFORM=windows -G "MinGW Makefiles"
make

# Linux
mkdir build_linux && cd build_linux
cmake .. -DTARGET_PLATFORM=linux
make

# STM32 (需要 ARM 工具链)
mkdir build_stm32 && cd build_stm32
cmake .. -DTARGET_PLATFORM=stm32 -DCMAKE_TOOLCHAIN_FILE=../cmake/toolchains/stm32-gcc-arm.cmake
make

# ESP32 (需要 ESP-IDF)
mkdir build_esp32 && cd build_esp32
cmake .. -DTARGET_PLATFORM=esp32 -DCMAKE_TOOLCHAIN_FILE=../cmake/toolchains/esp32-idf.cmake
make

# HarmonyOS (需要 DevEco Studio)
mkdir build_harmony && cd build_harmony
cmake .. -DTARGET_PLATFORM=harmonyos -DCMAKE_TOOLCHAIN_FILE=../cmake/toolchains/harmonyos.cmake
make
```

## UI 功能

- 4 页导航：Home / Device / Alert / Settings
- Settings 可配置：UART、Network、BLE、WiFi、Display、Log
- WiFi 支持 STA/AP 模式、频段选择、热点配置
- BLE 支持主从模式、UUID 配置
- Log 支持 Console/File/UART 输出，按大小轮转

## 日志系统

- 5 级日志：None/Fatal/Error/Warn/Info/Debug
- 多目标输出：Console（带颜色）、File（按大小轮转）、UART
- 文件轮转：达到阈值自动 .log → .log.1
- 容错：文件被删除后自动重建
