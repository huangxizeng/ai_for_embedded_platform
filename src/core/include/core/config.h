#ifndef CONFIG_H
#define CONFIG_H

#include "core/types.h"
#include <stdint.h>
#include <stdbool.h>

typedef enum {
    UART_IF_RS232 = 0,
    UART_IF_RS485,
    UART_IF_TTL,
    UART_IF_MAX,
} uart_interface_t;

typedef struct {
    uint32_t         baudrate;
    uint8_t          data_bits;
    uint8_t          stop_bits;
    uint8_t          parity;
    bool             flow_control;
    uart_interface_t interface_type;
    uint8_t          de_pin;
} config_uart_t;

typedef struct {
    char     ip[16];
    uint16_t port;
} config_network_t;

typedef enum {
    BLE_MODE_SLAVE = 0,
    BLE_MODE_MASTER,
    BLE_MODE_MAX,
} ble_mode_t;

typedef struct {
    char       device_name[32];
    ble_mode_t mode;
    char       service_uuid[37];
    char       tx_uuid[37];
    char       rx_uuid[37];
    uint16_t   mtu_size;
    uint16_t   adv_interval;
} config_ble_t;

typedef enum {
    WIFI_BAND_2G4 = 0,
    WIFI_BAND_5G,
    WIFI_BAND_BOTH,
    WIFI_BAND_MAX,
} wifi_band_t;

typedef enum {
    WIFI_MODE_STA = 0,
    WIFI_MODE_AP,
    WIFI_MODE_STA_AP,
    WIFI_MODE_MAX,
} wifi_mode_t;

typedef enum {
    WIFI_PROTO_HTTP = 0,
    WIFI_PROTO_MQTT,
    WIFI_PROTO_TCP,
    WIFI_PROTO_UDP,
    WIFI_PROTO_MAX,
} wifi_protocol_t;

typedef struct {
    wifi_mode_t     mode;
    wifi_band_t     band;
    char            ssid[33];
    char            password[64];
    char            ap_ssid[33];
    char            ap_password[64];
    wifi_protocol_t default_protocol;
    uint8_t         ap_channel;
    uint16_t        ap_max_conn;
    char            static_ip[16];
    char            gateway[16];
    char            dns[16];
} config_wifi_t;

typedef struct {
    uint32_t max_history;
    uint32_t max_handlers;
} config_alert_t;

typedef struct {
    uint32_t max_count;
    uint32_t name_len;
} config_device_t;

typedef struct {
    uint32_t max_frame_size;
    uint32_t max_protos;
} config_protocol_t;

typedef struct {
    uint16_t screen_width;
    uint16_t screen_height;
    uint8_t  color_depth;
    uint8_t  theme;
} config_display_t;

typedef struct {
    uint8_t  level;
    uint8_t  targets;
    char     file_path[128];
    uint32_t file_max_size;
    uint8_t  uart_port;
    uint32_t uart_baudrate;
    bool     show_timestamp;
    bool     show_module;
} config_log_t;

typedef struct {
    config_uart_t     uart;
    config_network_t  network;
    config_ble_t      ble;
    config_wifi_t     wifi;
    config_alert_t    alert;
    config_device_t   device;
    config_protocol_t protocol;
    config_display_t  display;
    config_log_t      log;
} app_config_t;

result_t config_init(void);
const app_config_t *config_get(void);
result_t config_set_uart(const config_uart_t *cfg);
result_t config_set_network(const config_network_t *cfg);
result_t config_set_ble(const config_ble_t *cfg);
result_t config_set_wifi(const config_wifi_t *cfg);
result_t config_set_alert(const config_alert_t *cfg);
result_t config_set_device(const config_device_t *cfg);
result_t config_set_protocol(const config_protocol_t *cfg);
result_t config_set_display(const config_display_t *cfg);
result_t config_set_log(const config_log_t *cfg);
result_t config_reset_defaults(void);
result_t config_save(void);
result_t config_load(void);

#endif
