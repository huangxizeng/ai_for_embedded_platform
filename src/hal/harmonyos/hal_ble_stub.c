#if !defined(OHOS_SDK)
#include "hal/hal_ble.h"
#include "core/log.h"

#define TAG "HAL_BLE_HARMONYOS"

static bool s_connected = false;
static bool s_scanning = false;

result_t hal_ble_init(const ble_config_t *config)
{
    (void)config;
    LOG_INFO(TAG, "BLE initialized (stub)");
    return RESULT_OK;
}

result_t hal_ble_send(const uint8_t *data, size_t len)
{
    (void)data;
    (void)len;
    return RESULT_OK;
}

result_t hal_ble_receive(uint8_t *buf, size_t len, size_t *actual, uint32_t timeout_ms)
{
    (void)buf; (void)len; (void)timeout_ms;
    if (actual) *actual = 0;
    return RESULT_OK;
}

result_t hal_ble_start_advertising(void)
{
    return RESULT_OK;
}

result_t hal_ble_stop_advertising(void)
{
    return RESULT_OK;
}

result_t hal_ble_start_scan(void)
{
    s_scanning = true;
    return RESULT_OK;
}

result_t hal_ble_stop_scan(void)
{
    s_scanning = false;
    return RESULT_OK;
}

result_t hal_ble_connect(const uint8_t *addr)
{
    (void)addr;
    s_connected = true;
    return RESULT_OK;
}

result_t hal_ble_disconnect(void)
{
    s_connected = false;
    return RESULT_OK;
}

bool hal_ble_is_connected(void)
{
    return s_connected;
}

bool hal_ble_is_scanning(void)
{
    return s_scanning;
}

void hal_ble_deinit(void)
{
    s_connected = false;
    s_scanning = false;
    LOG_INFO(TAG, "BLE deinitialized");
}
#endif
