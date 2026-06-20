#ifdef PLATFORM_STM32

#include "hal/hal_wifi.h"
#include "hal/hal.h"
#include "core/log.h"
#include <string.h>
#include <stdio.h>

#define TAG "HAL_WIFI_AT"

#define AT_UART_PORT    UART_PORT_0
#define AT_BAUD_RATE    115200
#define AT_RX_BUF_SIZE  1024
#define AT_CMD_TIMEOUT  5000

static bool s_initialized = false;
static bool s_connected = false;
static bool s_ap_running = false;
static config_wifi_t s_config;
static char s_ip[16] = "0.0.0.0";

static wifi_event_cb s_event_cb = NULL;
static void *s_event_user_data = NULL;

static result_t at_send_cmd(const char *cmd, const char *expect, uint32_t timeout_ms)
{
    size_t cmd_len = strlen(cmd);
    result_t ret = hal_uart_send(AT_UART_PORT, (const uint8_t *)cmd, cmd_len, 1000);
    if (ret != RESULT_OK) return ret;

    hal_uart_send(AT_UART_PORT, (const uint8_t *)"\r\n", 2, 100);

    uint8_t buf[256];
    size_t total = 0;
    uint32_t start = hal_get_tick_ms();

    while ((hal_get_tick_ms() - start) < timeout_ms) {
        size_t actual = 0;
        ret = hal_uart_receive(AT_UART_PORT, buf + total, sizeof(buf) - total - 1, &actual, 100);
        if (actual > 0) {
            total += actual;
            buf[total] = '\0';
            if (expect && strstr((char *)buf, expect)) {
                return RESULT_OK;
            }
            if (strstr((char *)buf, "ERROR") || strstr((char *)buf, "FAIL")) {
                return RESULT_ERROR;
            }
        }
    }

    return expect ? RESULT_TIMEOUT : RESULT_OK;
}

result_t hal_wifi_init(const config_wifi_t *config)
{
    if (!config) return RESULT_INVALID_PARAM;
    memcpy(&s_config, config, sizeof(config_wifi_t));

    uart_config_t uart_cfg = {
        .baudrate = AT_BAUD_RATE,
        .data_bits = 8,
        .stop_bits = 1,
        .parity = 0,
        .flow_control = false,
    };
    hal_uart_init(AT_UART_PORT, &uart_cfg);

    at_send_cmd("AT", "OK", 1000);
    at_send_cmd("AT+GMR", "OK", 1000);
    at_send_cmd("AT+CWMODE=1", "OK", 1000);

    s_initialized = true;
    LOG_INFO(TAG, "WiFi AT initialized: mode=%d ssid=%s ap=%s",
             config->mode, config->ssid, config->ap_ssid);
    return RESULT_OK;
}

result_t hal_wifi_start(void)
{
    if (!s_initialized) return RESULT_ERROR;

    if (s_config.mode == WIFI_MODE_STA || s_config.mode == WIFI_MODE_STA_AP) {
        if (s_config.ssid[0]) {
            char cmd[256];
            snprintf(cmd, sizeof(cmd), "AT+CWJAP=\"%s\",\"%s\"", s_config.ssid, s_config.password);
            if (at_send_cmd(cmd, "OK", 15000) == RESULT_OK) {
                s_connected = true;
                at_send_cmd("AT+CIFSR", "OK", 2000);
            }
        }
    }

    if (s_config.mode == WIFI_MODE_AP || s_config.mode == WIFI_MODE_STA_AP) {
        hal_wifi_start_ap(s_config.ap_ssid, s_config.ap_password, s_config.ap_channel);
    }

    LOG_INFO(TAG, "WiFi started, connected=%d", s_connected);
    if (s_event_cb) s_event_cb(s_connected ? "connected" : "disconnected", s_event_user_data);
    return RESULT_OK;
}

result_t hal_wifi_stop(void)
{
    if (!s_initialized) return RESULT_ERROR;
    at_send_cmd("AT+CWQAP", "OK", 3000);
    s_connected = false;
    s_ap_running = false;
    LOG_INFO(TAG, "WiFi stopped");
    return RESULT_OK;
}

result_t hal_wifi_connect_ap(const char *ssid, const char *password)
{
    if (!s_initialized || !ssid) return RESULT_INVALID_PARAM;

    at_send_cmd("AT+CWMODE=1", "OK", 1000);

    char cmd[256];
    if (password && password[0]) {
        snprintf(cmd, sizeof(cmd), "AT+CWJAP=\"%s\",\"%s\"", ssid, password);
    } else {
        snprintf(cmd, sizeof(cmd), "AT+CWJAP=\"%s\"", ssid);
    }

    result_t ret = at_send_cmd(cmd, "OK", 15000);
    s_connected = (ret == RESULT_OK);

    if (s_connected) {
        at_send_cmd("AT+CIFSR", "OK", 2000);
    }

    LOG_INFO(TAG, "Connect to %s: %s", ssid, s_connected ? "OK" : "FAIL");
    if (s_event_cb) s_event_cb(s_connected ? "connected" : "disconnected", s_event_user_data);
    return s_connected ? RESULT_OK : RESULT_ERROR;
}

result_t hal_wifi_disconnect(void)
{
    if (!s_initialized) return RESULT_ERROR;
    at_send_cmd("AT+CWQAP", "OK", 3000);
    s_connected = false;
    LOG_INFO(TAG, "Disconnected");
    if (s_event_cb) s_event_cb("disconnected", s_event_user_data);
    return RESULT_OK;
}

result_t hal_wifi_start_ap(const char *ssid, const char *password, uint8_t channel)
{
    if (!s_initialized || !ssid) return RESULT_INVALID_PARAM;

    at_send_cmd("AT+CWMODE=2", "OK", 1000);

    char cmd[256];
    if (password && password[0]) {
        snprintf(cmd, sizeof(cmd), "AT+CWSAP=\"%s\",\"%s\",%d,3", ssid, password, channel);
    } else {
        snprintf(cmd, sizeof(cmd), "AT+CWSAP=\"%s\",\"\",%d,0", ssid, channel);
    }

    result_t ret = at_send_cmd(cmd, "OK", 3000);
    s_ap_running = (ret == RESULT_OK);

    if (s_ap_running) {
        at_send_cmd("AT+CIPMUX=1", "OK", 1000);
        at_send_cmd("AT+CIPSERVER=1,80", "OK", 1000);
    }

    LOG_INFO(TAG, "AP started: %s ch=%u ret=%d", ssid, channel, ret);
    if (s_event_cb) s_event_cb(s_ap_running ? "ap_started" : "ap_failed", s_event_user_data);
    return s_ap_running ? RESULT_OK : RESULT_ERROR;
}

result_t hal_wifi_stop_ap(void)
{
    if (!s_initialized) return RESULT_ERROR;
    at_send_cmd("AT+CIPSERVER=0", "OK", 1000);
    at_send_cmd("AT+CWMODE=1", "OK", 1000);
    s_ap_running = false;
    LOG_INFO(TAG, "AP stopped");
    return RESULT_OK;
}

result_t hal_wifi_scan(wifi_scan_cb cb, void *user_data)
{
    if (!s_initialized) return RESULT_ERROR;

    char buf[4096] = {0};
    at_send_cmd("AT+CWLAP", "OK", 10000);

    if (cb) {
        char ssid[64] = {0};
        int rssi;
        int idx = 0;
        while (1) {
            memset(ssid, 0, sizeof(ssid));
            rssi = 0;
            int ret = sscanf(buf + idx, "+CWLAP:(%*d),\"%63[^\"]\",%d", ssid, &rssi);
            if (ret < 1) break;
            if (ssid[0]) {
                wifi_band_t band = WIFI_BAND_2G4;
                cb(ssid, (int8_t)rssi, band, user_data);
            }
            char *next = strchr(buf + idx, '+');
            if (!next) break;
            idx = next - buf;
        }
    }
    return RESULT_OK;
}

result_t hal_wifi_get_ip(char *ip, size_t len)
{
    if (!ip || len == 0) return RESULT_INVALID_PARAM;
    strncpy(ip, s_ip, len - 1);
    return RESULT_OK;
}

result_t hal_wifi_get_mac(char *mac, size_t len)
{
    if (!mac || len == 0) return RESULT_INVALID_PARAM;
    at_send_cmd("AT+CIFSR", "OK", 2000);
    strncpy(mac, "00:00:00:00:00:00", len - 1);
    return RESULT_OK;
}

result_t hal_wifi_set_event_cb(wifi_event_cb cb, void *user_data)
{
    s_event_cb = cb;
    s_event_user_data = user_data;
    return RESULT_OK;
}

bool hal_wifi_is_connected(void) { return s_connected; }
bool hal_wifi_is_ap_running(void) { return s_ap_running; }

void hal_wifi_deinit(void)
{
    at_send_cmd("AT+CWMODE=0", "OK", 1000);
    hal_uart_deinit(AT_UART_PORT);
    s_initialized = false;
    s_connected = false;
    s_ap_running = false;
    LOG_INFO(TAG, "WiFi deinitialized");
}

#endif
