# 工具链配置指南

## 1. STM32 (ARM GCC)

### 下载地址
- **ARM官方**: https://developer.arm.com/downloads/-/gnu-rm
- **xPack版本**: https://github.com/xpack-dev-tools/arm-none-eabi-gcc-xpack/releases

### 安装步骤
1. 下载 `arm-gnu-toolchain-*-mingw-w64-i686-arm-none-eabi.zip`
2. 解压到 `C:\arm-none-eabi-gcc`
3. 添加到 PATH: `C:\arm-none-eabi-gcc\bin`

### 验证
```bash
arm-none-eabi-gcc --version
```

### 编译命令
```bash
cmake -B build-stm32 -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/stm32-gcc-arm.cmake -DTARGET_PLATFORM=stm32
cmake --build build-stm32
```

---

## 2. ESP32 (ESP-IDF)

### 下载地址
- **官方**: https://docs.espressif.com/projects/esp-idf/en/latest/esp32/get-started/
- **GitHub**: https://github.com/espressif/esp-idf

### 安装步骤
1. 安装 Python 3.8+
2. 安装 Git
3. 克隆 ESP-IDF:
   ```bash
   git clone https://github.com/espressif/esp-idf.git -b v5.2
   cd esp-idf
   ./install.bat
   ```
4. 设置环境变量: `IDF_PATH=C:\path\to\esp-idf`

### 验证
```bash
idf.py --version
```

### 编译命令
```bash
# 需要在 ESP-IDF 环境中运行
cmake -B build-esp32 -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/esp32-idf.cmake -DTARGET_PLATFORM=esp32
cmake --build build-esp32
```

---

## 3. HarmonyOS (DevEco Studio)

### 下载地址
- **DevEco Studio**: https://developer.huawei.com/consumer/cn/devecostudio/
- **HarmonyOS SDK**: https://developer.huawei.com/consumer/cn/download/

### 安装步骤
1. 下载并安装 DevEco Studio
2. 通过 DevEco Studio 安装 HarmonyOS SDK
3. 设置环境变量: `HARMONYOS_NDK=C:\path\to\harmonyos\sdk`

### 验证
```bash
# 在 DevEco Studio Terminal 中运行
hdc version
```

### 编译命令
```bash
cmake -B build-harmony -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/harmonyos.cmake -DTARGET_PLATFORM=harmonyos
cmake --build build-harmony
```

---

## 4. PlatformIO (可选)

PlatformIO 可以自动管理工具链：

```bash
# 安装 PlatformIO
pip install platformio

# 安装 STM32 平台
pio pkg install -g -p ststm32

# 安装 ESP32 平台
pio pkg install -g -p espressif32
```

---

## 快速验证所有平台

安装工具链后，运行以下命令验证：

```bash
# Linux (已验证通过)
cmake -B build-linux -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/linux-gcc.cmake -DTARGET_PLATFORM=linux
cmake --build build-linux

# Windows (已验证通过)
cmake -B build-win -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/windows-mingw.cmake -DTARGET_PLATFORM=windows
cmake --build build-win

# STM32
cmake -B build-stm32 -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/stm32-gcc-arm.cmake -DTARGET_PLATFORM=stm32
cmake --build build-stm32

# ESP32
cmake -B build-esp32 -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/esp32-idf.cmake -DTARGET_PLATFORM=esp32
cmake --build build-esp32

# HarmonyOS
cmake -B build-harmony -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/harmonyos.cmake -DTARGET_PLATFORM=harmonyos
cmake --build build-harmony
```
