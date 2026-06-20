#ifndef PLATFORM_ESP32
#include "hal/hal_wifi.h"
#include "core/log.h"

#define TAG "HAL_WIFI"

static bool s_connected = false;
static bool s_ap_running = false;

result_t hal_wifi_init(const config_wifi_t *config) { (void)config; return RESULT_OK; }
result_t hal_wifi_start(void) { return RESULT_OK; }
result_t hal_wifi_stop(void) { s_connected = false; s_ap_running = false; return RESULT_OK; }
result_t hal_wifi_connect_ap(const char *ssid, const char *password) { (void)ssid; (void)password; s_connected = true; return RESULT_OK; }
result_t hal_wifi_disconnect(void) { s_connected = false; return RESULT_OK; }
result_t hal_wifi_start_ap(const char *ssid, const char *password, uint8_t channel) { (void)ssid; (void)password; (void)channel; s_ap_running = true; return RESULT_OK; }
result_t hal_wifi_stop_ap(void) { s_ap_running = false; return RESULT_OK; }
result_t hal_wifi_scan(wifi_scan_cb cb, void *user_data) { (void)cb; (void)user_data; return RESULT_OK; }
result_t hal_wifi_get_ip(char *ip, size_t len) { (void)ip; (void)len; return RESULT_OK; }
result_t hal_wifi_get_mac(char *mac, size_t len) { (void)mac; (void)len; return RESULT_OK; }
result_t hal_wifi_set_event_cb(wifi_event_cb cb, void *user_data) { (void)cb; (void)user_data; return RESULT_OK; }
bool hal_wifi_is_connected(void) { return s_connected; }
bool hal_wifi_is_ap_running(void) { return s_ap_running; }
void hal_wifi_deinit(void) { s_connected = false; s_ap_running = false; }
#endif
