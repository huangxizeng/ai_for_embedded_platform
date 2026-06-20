#ifndef HAL_BLE_H
#define HAL_BLE_H

#include "core/types.h"
#include <stdint.h>
#include <stdbool.h>

#define BLE_UUID_LEN 37

typedef void (*ble_rx_cb)(const uint8_t *data, size_t len, void *user_data);
typedef void (*ble_conn_cb)(bool connected, void *user_data);

typedef enum {
    BLE_ROLE_SLAVE = 0,
    BLE_ROLE_MASTER,
} ble_role_t;

typedef struct {
    const char *device_name;
    ble_role_t  role;
    char        service_uuid[BLE_UUID_LEN];
    char        tx_uuid[BLE_UUID_LEN];
    char        rx_uuid[BLE_UUID_LEN];
    uint16_t    mtu_size;
    uint16_t    adv_interval;
    ble_rx_cb   rx_callback;
    ble_conn_cb conn_callback;
    void       *user_data;
} ble_config_t;

result_t hal_ble_init(const ble_config_t *config);
result_t hal_ble_send(const uint8_t *data, size_t len);
result_t hal_ble_receive(uint8_t *buf, size_t len, size_t *actual, uint32_t timeout_ms);
result_t hal_ble_start_advertising(void);
result_t hal_ble_stop_advertising(void);
result_t hal_ble_start_scan(void);
result_t hal_ble_stop_scan(void);
result_t hal_ble_connect(const uint8_t *addr);
result_t hal_ble_disconnect(void);
bool     hal_ble_is_connected(void);
bool     hal_ble_is_scanning(void);
void     hal_ble_deinit(void);

#endif
