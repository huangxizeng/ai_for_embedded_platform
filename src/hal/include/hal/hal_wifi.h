#ifndef HAL_WIFI_H
#define HAL_WIFI_H

#include "core/types.h"
#include "core/config.h"

typedef void (*wifi_scan_cb)(const char *ssid, int8_t rssi, wifi_band_t band, void *user_data);
typedef void (*wifi_event_cb)(const char *event, void *user_data);

result_t hal_wifi_init(const config_wifi_t *config);
result_t hal_wifi_start(void);
result_t hal_wifi_stop(void);
result_t hal_wifi_connect_ap(const char *ssid, const char *password);
result_t hal_wifi_disconnect(void);
result_t hal_wifi_start_ap(const char *ssid, const char *password, uint8_t channel);
result_t hal_wifi_stop_ap(void);
result_t hal_wifi_scan(wifi_scan_cb cb, void *user_data);
result_t hal_wifi_get_ip(char *ip, size_t len);
result_t hal_wifi_get_mac(char *mac, size_t len);
result_t hal_wifi_set_event_cb(wifi_event_cb cb, void *user_data);
bool     hal_wifi_is_connected(void);
bool     hal_wifi_is_ap_running(void);
void     hal_wifi_deinit(void);

#endif
