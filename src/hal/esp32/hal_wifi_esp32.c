#ifdef PLATFORM_ESP32

#include "hal/hal_wifi.h"
#include "core/log.h"
#include <string.h>

#define TAG "HAL_WIFI_ESP32"

#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "nvs_flash.h"

static bool s_initialized = false;
static bool s_connected = false;
static bool s_ap_running = false;
static config_wifi_t s_config;
static esp_netif_t *s_sta_netif = NULL;
static esp_netif_t *s_ap_netif = NULL;

static wifi_scan_cb s_scan_cb = NULL;
static wifi_event_cb s_event_cb = NULL;
static void *s_scan_user_data = NULL;
static void *s_event_user_data = NULL;

static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                                int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT) {
        switch (event_id) {
        case WIFI_EVENT_STA_START:
            esp_wifi_connect();
            break;
        case WIFI_EVENT_STA_DISCONNECTED:
            s_connected = false;
            if (s_event_cb) s_event_cb("disconnected", s_event_user_data);
            break;
        case WIFI_EVENT_AP_STACONNECTED:
            if (s_event_cb) s_event_cb("sta_connected", s_event_user_data);
            break;
        case WIFI_EVENT_AP_STADISCONNECTED:
            if (s_event_cb) s_event_cb("sta_disconnected", s_event_user_data);
            break;
        default:
            break;
        }
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        LOG_INFO(TAG, "Got IP: " IPSTR, IP2STR(&event->ip_info.ip));
        s_connected = true;
        if (s_event_cb) s_event_cb("connected", s_event_user_data);
    }
}

result_t hal_wifi_init(const config_wifi_t *config)
{
    if (!config) return RESULT_INVALID_PARAM;
    memcpy(&s_config, config, sizeof(config_wifi_t));

    nvs_flash_init();
    esp_netif_init();
    esp_event_loop_create_default();

    s_sta_netif = esp_netif_create_default_wifi_sta();
    s_ap_netif = esp_netif_create_default_wifi_ap();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    esp_event_handler_instance_t inst_any_id;
    esp_event_handler_instance_t inst_got_ip;
    esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                        &wifi_event_handler, NULL, &inst_any_id);
    esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                        &wifi_event_handler, NULL, &inst_got_ip);

    s_initialized = true;
    LOG_INFO(TAG, "WiFi initialized: mode=%d band=%d ssid=%s ap=%s",
             config->mode, config->band, config->ssid, config->ap_ssid);
    return RESULT_OK;
}

result_t hal_wifi_start(void)
{
    if (!s_initialized) return RESULT_ERROR;

    if (s_config.mode == WIFI_MODE_STA || s_config.mode == WIFI_MODE_STA_AP) {
        wifi_config_t wifi_config = {0};
        strncpy((char *)wifi_config.sta.ssid, s_config.ssid, sizeof(wifi_config.sta.ssid) - 1);
        strncpy((char *)wifi_config.sta.password, s_config.password, sizeof(wifi_config.sta.password) - 1);

        esp_wifi_set_mode(s_config.mode == WIFI_MODE_STA_AP ? WIFI_MODE_APSTA : WIFI_MODE_STA);
        esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
        esp_wifi_start();
    }

    if (s_config.mode == WIFI_MODE_AP || s_config.mode == WIFI_MODE_STA_AP) {
        hal_wifi_start_ap(s_config.ap_ssid, s_config.ap_password, s_config.ap_channel);
    }

    return RESULT_OK;
}

result_t hal_wifi_stop(void)
{
    if (!s_initialized) return RESULT_ERROR;
    esp_wifi_stop();
    s_connected = false;
    s_ap_running = false;
    return RESULT_OK;
}

result_t hal_wifi_connect_ap(const char *ssid, const char *password)
{
    if (!s_initialized || !ssid) return RESULT_INVALID_PARAM;

    wifi_config_t wifi_config = {0};
    strncpy((char *)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid) - 1);
    if (password) strncpy((char *)wifi_config.sta.password, password, sizeof(wifi_config.sta.password) - 1);

    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
    esp_wifi_start();
    return RESULT_OK;
}

result_t hal_wifi_disconnect(void)
{
    if (!s_initialized) return RESULT_ERROR;
    esp_wifi_disconnect();
    s_connected = false;
    return RESULT_OK;
}

result_t hal_wifi_start_ap(const char *ssid, const char *password, uint8_t channel)
{
    if (!s_initialized || !ssid) return RESULT_INVALID_PARAM;

    wifi_config_t ap_config = {0};
    strncpy((char *)ap_config.ap.ssid, ssid, sizeof(ap_config.ap.ssid) - 1);
    if (password) strncpy((char *)ap_config.ap.password, password, sizeof(ap_config.ap.password) - 1);
    ap_config.ap.ssid_len = strlen(ssid);
    ap_config.ap.channel = channel;
    ap_config.ap.max_connection = s_config.ap_max_conn;
    ap_config.ap.authmode = password && password[0] ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN;

    esp_wifi_set_mode(WIFI_MODE_AP);
    esp_wifi_set_config(WIFI_IF_AP, &ap_config);
    esp_wifi_start();

    s_ap_running = true;
    return RESULT_OK;
}

result_t hal_wifi_stop_ap(void)
{
    if (!s_initialized) return RESULT_ERROR;
    esp_wifi_stop();
    s_ap_running = false;
    return RESULT_OK;
}

result_t hal_wifi_scan(wifi_scan_cb cb, void *user_data)
{
    if (!s_initialized) return RESULT_ERROR;
    s_scan_cb = cb;
    s_scan_user_data = user_data;

    wifi_scan_config_t scan_config = {0};
    esp_wifi_scan_start(&scan_config, true);

    uint16_t ap_count = 0;
    esp_wifi_scan_get_ap_num(&ap_count);
    wifi_ap_record_t *ap_records = malloc(sizeof(wifi_ap_record_t) * ap_count);
    if (ap_records) {
        esp_wifi_scan_get_ap_records(&ap_count, ap_records);
        for (uint16_t i = 0; i < ap_count; i++) {
            if (cb) {
                wifi_band_t band = (ap_records[i].primary > 14) ? WIFI_BAND_5G : WIFI_BAND_2G4;
                cb((const char *)ap_records[i].ssid, ap_records[i].rssi, band, user_data);
            }
        }
        free(ap_records);
    }
    return RESULT_OK;
}

result_t hal_wifi_get_ip(char *ip, size_t len)
{
    if (!ip || len == 0) return RESULT_INVALID_PARAM;
    esp_netif_ip_info_t ip_info;
    if (esp_netif_get_ip_info(s_sta_netif, &ip_info) == ESP_OK) {
        snprintf(ip, len, IPSTR, IP2STR(&ip_info.ip));
    }
    return RESULT_OK;
}

result_t hal_wifi_get_mac(char *mac, size_t len)
{
    if (!mac || len == 0) return RESULT_INVALID_PARAM;
    uint8_t mac_addr[6];
    esp_wifi_get_mac(WIFI_IF_STA, mac_addr);
    snprintf(mac, len, "%02X:%02X:%02X:%02X:%02X:%02X",
             mac_addr[0], mac_addr[1], mac_addr[2],
             mac_addr[3], mac_addr[4], mac_addr[5]);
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
    esp_wifi_stop();
    esp_wifi_deinit();
    s_initialized = false;
    s_connected = false;
    s_ap_running = false;
}

#endif
