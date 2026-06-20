set(HAL_SOURCES "")

if(TARGET_PLATFORM STREQUAL "linux")
    list(APPEND HAL_SOURCES
        linux/hal_main_linux.c
        linux/hal_gpio_linux.c
        linux/hal_uart_linux.c
        linux/hal_flash_linux.c
        linux/hal_timer_linux.c
        linux/hal_network_linux.c
    )
    if(EXISTS "/usr/include/bluetooth/bluetooth.h")
        list(APPEND HAL_SOURCES linux/hal_ble_linux.c)
    endif()
    if(EXISTS "/usr/include/linux/wireless.h")
        list(APPEND HAL_SOURCES linux/hal_wifi_linux.c)
    else()
        list(APPEND HAL_SOURCES common/hal_wifi_stub.c)
    endif()
elseif(TARGET_PLATFORM STREQUAL "stm32")
    list(APPEND HAL_SOURCES
        stm32/hal_stub.c
    )
    if(STM32WB)
        list(APPEND HAL_SOURCES stm32/hal_ble_stm32.c)
    endif()
    if(CMAKE_C_COMPILER MATCHES "arm-")
        list(APPEND HAL_SOURCES stm32/hal_wifi_stm32.c)
    else()
        list(APPEND HAL_SOURCES common/hal_wifi_stub.c)
    endif()
elseif(TARGET_PLATFORM STREQUAL "esp32")
    list(APPEND HAL_SOURCES
        esp32/hal_stub.c
    )
    if(ESP_IDF)
        list(APPEND HAL_SOURCES esp32/hal_ble_esp32.c esp32/hal_wifi_esp32.c)
    else()
        list(APPEND HAL_SOURCES common/hal_wifi_stub.c)
    endif()
elseif(TARGET_PLATFORM STREQUAL "windows")
    list(APPEND HAL_SOURCES
        windows/hal_main_windows.c
        windows/hal_gpio_windows.c
        windows/hal_uart_windows.c
        windows/hal_flash_windows.c
        windows/hal_timer_windows.c
        windows/hal_network_windows.c
        windows/hal_ble_windows.c
        windows/hal_wifi_windows.c
    )
elseif(TARGET_PLATFORM STREQUAL "harmonyos")
    list(APPEND HAL_SOURCES
        harmonyos/hal_main_harmonyos.c
        harmonyos/hal_gpio_harmonyos.c
        harmonyos/hal_uart_harmonyos.c
        harmonyos/hal_flash_harmonyos.c
        harmonyos/hal_timer_harmonyos.c
        harmonyos/hal_network_harmonyos.c
    )
    if(OHOS_SDK)
        list(APPEND HAL_SOURCES harmonyos/hal_ble_harmonyos.c harmonyos/hal_wifi_harmonyos.c)
    else()
        list(APPEND HAL_SOURCES harmonyos/hal_ble_stub.c common/hal_wifi_stub.c)
    endif()
endif()

add_library(hal STATIC ${HAL_SOURCES})
target_include_directories(hal PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(hal PRIVATE core)

if(TARGET_PLATFORM STREQUAL "windows")
    target_link_libraries(hal PUBLIC ws2_32)
endif()
