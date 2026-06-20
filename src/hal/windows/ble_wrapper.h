#ifndef BLE_WRAPPER_H
#define BLE_WRAPPER_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*ble_rx_cb_wrapper)(const uint8_t *data, size_t len, void *user_data);
typedef void (*ble_conn_cb_wrapper)(bool connected, void *user_data);

typedef struct {
    const char *device_name;
    ble_rx_cb_wrapper rx_callback;
    ble_conn_cb_wrapper conn_callback;
    void *user_data;
} ble_config_wrapper_t;

int ble_init_wrapper(const ble_config_wrapper_t *config);
int ble_send_wrapper(const uint8_t *data, size_t len);
int ble_start_advertising_wrapper(void);
int ble_stop_advertising_wrapper(void);
bool ble_is_connected_wrapper(void);
void ble_deinit_wrapper(void);

#ifdef __cplusplus
}
#endif

#endif
