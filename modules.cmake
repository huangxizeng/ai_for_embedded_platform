# =============================================================================
# Module Configuration
# =============================================================================
# Set each module to ON/OFF to control whether it participates in compilation.
# This file is the single source of truth for module selection.
# =============================================================================

# --- Core (always required) ---
option(MODULE_CORE       "Core: event bus, module system, logging"    ON)

# --- HAL (always required, platform-specific) ---
option(MODULE_HAL        "Hardware Abstraction Layer"                 ON)

# --- Domain modules ---
option(MODULE_ALERT      "Alert/alarm system"                         ON)
option(MODULE_STORAGE    "Data persistence (Flash/EEPROM KV store)"   ON)
option(MODULE_COMM       "Communication interfaces (DIO/UART/BLE/HTTP)" ON)
option(MODULE_PROTOCOL   "Protocol framework (Modbus RTU/TCP, custom)" ON)
option(MODULE_DEVICE     "Device management and state machine"        ON)

# --- UI ---
option(MODULE_UI_LVGL    "LVGL-based UI module"                       ON)

# --- Platform selection ---
set(TARGET_PLATFORM "linux" CACHE STRING "Target platform (linux|stm32|esp32|windows|harmonyos)")
set_property(CACHE TARGET_PLATFORM PROPERTY STRINGS linux stm32 esp32 windows harmonyos)

# --- Build options ---
option(BUILD_TESTS       "Build unit tests (Linux only)"              ON)
