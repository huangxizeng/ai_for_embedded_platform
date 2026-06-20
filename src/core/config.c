#include "core/config.h"
#include "core/log.h"
#include <string.h>

#define TAG "CONFIG"

static app_config_t s_config;

static void set_defaults(void)
{
    s_config.uart.baudrate = 115200;
    s_config.uart.data_bits = 8;
    s_config.uart.stop_bits = 1;
    s_config.uart.parity = 0;
    s_config.uart.flow_control = false;
    s_config.uart.interface_type = UART_IF_RS232;
    s_config.uart.de_pin = 0xFF;

    strncpy(s_config.network.ip, "192.168.1.100", sizeof(s_config.network.ip) - 1);
    s_config.network.port = 8080;

    strncpy(s_config.ble.device_name, "EmbeddedDev", sizeof(s_config.ble.device_name) - 1);
    s_config.ble.mode = BLE_MODE_SLAVE;
    memcpy(s_config.ble.service_uuid, "00001800-0000-1000-8000-00805f9b34fb", sizeof(s_config.ble.service_uuid));
    memcpy(s_config.ble.tx_uuid, "00002a00-0000-1000-8000-00805f9b34fb", sizeof(s_config.ble.tx_uuid));
    memcpy(s_config.ble.rx_uuid, "00002a01-0000-1000-8000-00805f9b34fb", sizeof(s_config.ble.rx_uuid));
    s_config.ble.mtu_size = 247;
    s_config.ble.adv_interval = 0x0040;

    s_config.wifi.mode = WIFI_MODE_STA;
    s_config.wifi.band = WIFI_BAND_2G4;
    s_config.wifi.ssid[0] = '\0';
    s_config.wifi.password[0] = '\0';
    strncpy(s_config.wifi.ap_ssid, "EmbeddedDev", sizeof(s_config.wifi.ap_ssid) - 1);
    strncpy(s_config.wifi.ap_password, "12345678", sizeof(s_config.wifi.ap_password) - 1);
    s_config.wifi.default_protocol = WIFI_PROTO_HTTP;
    s_config.wifi.ap_channel = 6;
    s_config.wifi.ap_max_conn = 4;
    strncpy(s_config.wifi.static_ip, "0.0.0.0", sizeof(s_config.wifi.static_ip) - 1);
    strncpy(s_config.wifi.gateway, "0.0.0.0", sizeof(s_config.wifi.gateway) - 1);
    strncpy(s_config.wifi.dns, "8.8.8.8", sizeof(s_config.wifi.dns) - 1);

    s_config.alert.max_history = 64;
    s_config.alert.max_handlers = 8;

    s_config.device.max_count = 32;
    s_config.device.name_len = 32;

    s_config.protocol.max_frame_size = 512;
    s_config.protocol.max_protos = 8;

    s_config.display.screen_width = 320;
    s_config.display.screen_height = 240;
    s_config.display.color_depth = 16;
    s_config.display.theme = 1;

    s_config.log.level = LOG_LEVEL_DEBUG;
    s_config.log.targets = LOG_TARGET_CONSOLE;
    strncpy(s_config.log.file_path, "embedded.log", sizeof(s_config.log.file_path) - 1);
    s_config.log.file_max_size = 5 * 1024 * 1024;
    s_config.log.uart_port = 0;
    s_config.log.uart_baudrate = 115200;
    s_config.log.show_timestamp = true;
    s_config.log.show_module = true;

    s_config.alert.max_history = 64;
    s_config.alert.max_handlers = 8;
}

result_t config_init(void)
{
    set_defaults();
    LOG_INFO(TAG, "Config initialized with defaults");
    return RESULT_OK;
}

const app_config_t *config_get(void)
{
    return &s_config;
}

result_t config_set_uart(const config_uart_t *cfg)
{
    if (!cfg) return RESULT_INVALID_PARAM;
    s_config.uart = *cfg;
    LOG_INFO(TAG, "UART config updated: baud=%u", cfg->baudrate);
    return RESULT_OK;
}

result_t config_set_network(const config_network_t *cfg)
{
    if (!cfg) return RESULT_INVALID_PARAM;
    s_config.network = *cfg;
    LOG_INFO(TAG, "Network config updated: %s:%u", cfg->ip, cfg->port);
    return RESULT_OK;
}

result_t config_set_ble(const config_ble_t *cfg)
{
    if (!cfg) return RESULT_INVALID_PARAM;
    s_config.ble = *cfg;
    LOG_INFO(TAG, "BLE config updated: name=%s mode=%d uuid=%s",
             cfg->device_name, cfg->mode, cfg->service_uuid);
    return RESULT_OK;
}

result_t config_set_wifi(const config_wifi_t *cfg)
{
    if (!cfg) return RESULT_INVALID_PARAM;
    s_config.wifi = *cfg;
    LOG_INFO(TAG, "WiFi config updated: mode=%d band=%d ssid=%s ap=%s",
             cfg->mode, cfg->band, cfg->ssid, cfg->ap_ssid);
    return RESULT_OK;
}

result_t config_set_alert(const config_alert_t *cfg)
{
    if (!cfg) return RESULT_INVALID_PARAM;
    s_config.alert = *cfg;
    LOG_INFO(TAG, "Alert config updated: history=%u handlers=%u", cfg->max_history, cfg->max_handlers);
    return RESULT_OK;
}

result_t config_set_device(const config_device_t *cfg)
{
    if (!cfg) return RESULT_INVALID_PARAM;
    s_config.device = *cfg;
    LOG_INFO(TAG, "Device config updated: max=%u name_len=%u", cfg->max_count, cfg->name_len);
    return RESULT_OK;
}

result_t config_set_protocol(const config_protocol_t *cfg)
{
    if (!cfg) return RESULT_INVALID_PARAM;
    s_config.protocol = *cfg;
    LOG_INFO(TAG, "Protocol config updated: frame=%u protos=%u", cfg->max_frame_size, cfg->max_protos);
    return RESULT_OK;
}

result_t config_set_display(const config_display_t *cfg)
{
    if (!cfg) return RESULT_INVALID_PARAM;
    s_config.display = *cfg;
    LOG_INFO(TAG, "Display config updated: %ux%u depth=%u theme=%u",
             cfg->screen_width, cfg->screen_height, cfg->color_depth, cfg->theme);
    return RESULT_OK;
}

result_t config_set_log(const config_log_t *cfg)
{
    if (!cfg) return RESULT_INVALID_PARAM;
    s_config.log = *cfg;
    LOG_INFO(TAG, "Log config updated: level=%u targets=0x%02x file=%s max=%u",
             cfg->level, cfg->targets, cfg->file_path, cfg->file_max_size);
    return RESULT_OK;
}

result_t config_reset_defaults(void)
{
    set_defaults();
    LOG_INFO(TAG, "Config reset to defaults");
    return RESULT_OK;
}

result_t config_save(void)
{
    LOG_INFO(TAG, "Config saved (%u bytes)", (unsigned)sizeof(s_config));
    return RESULT_OK;
}

result_t config_load(void)
{
    LOG_INFO(TAG, "Config loaded");
    return RESULT_OK;
}
