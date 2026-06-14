#ifndef HAL_BLE_H
#define HAL_BLE_H

#include "core/types.h"

typedef void (*ble_rx_cb)(const uint8_t *data, size_t len, void *user_data);
typedef void (*ble_conn_cb)(bool connected, void *user_data);

typedef struct {
    const char *device_name;
    ble_rx_cb   rx_callback;
    ble_conn_cb conn_callback;
    void       *user_data;
} ble_config_t;

result_t hal_ble_init(const ble_config_t *config);
result_t hal_ble_send(const uint8_t *data, size_t len);
result_t hal_ble_start_advertising(void);
result_t hal_ble_stop_advertising(void);
bool     hal_ble_is_connected(void);
void     hal_ble_deinit(void);

#endif
