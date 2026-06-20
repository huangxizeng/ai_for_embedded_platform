#ifdef PLATFORM_HARMONYOS

#include "hal/hal_wifi.h"
#include "core/log.h"
#include <string.h>

#define TAG "HAL_WIFI_OHOS"

#include "wifi_manager.h"
#include "wifi_device.h"
#include "wifi_ap.h"
#include "wifi_scan.h"

static bool s_initialized = false;
static bool s_connected = false;
static bool s_ap_running = false;
static config_wifi_t s_config;
static char s_ip[16] = "0.0.0.0";

static wifi_event_cb s_event_cb = NULL;
static void *s_event_user_data = NULL;

static WifiDeviceState s_wifi_state = WIFI_STATE_NOT_CONNECTED;

static void on_wifi_state_changed(WifiDeviceState state)
{
    s_wifi_state = state;
    if (state == WIFI_STATE_CONNECTED) {
        s_connected = true;
        LOG_INFO(TAG, "WiFi connected");
        if (s_event_cb) s_event_cb("connected", s_event_user_data);
    } else if (state == WIFI_STATE_DISCONNECTED) {
        s_connected = false;
        LOG_INFO(TAG, "WiFi disconnected");
        if (s_event_cb) s_event_cb("disconnected", s_event_user_data);
    }
}

static void on_ap_state_changed(WifiApState state)
{
    if (state == WIFI_AP_STATE_STARTED) {
        s_ap_running = true;
        LOG_INFO(TAG, "AP started");
        if (s_event_cb) s_event_cb("ap_started", s_event_user_data);
    } else if (state == WIFI_AP_STATE_STOPPED) {
        s_ap_running = false;
        LOG_INFO(TAG, "AP stopped");
        if (s_event_cb) s_event_cb("ap_stopped", s_event_user_data);
    }
}

static WifiEventCallback s_wifi_callbacks = {
    .onWifiStateChanged = on_wifi_state_changed,
    .onWifiConnectionChanged = NULL,
    .onWifiScanResult = NULL,
    .onHotspotStaJoin = NULL,
    .onHotspotStaLeave = NULL,
    .onHotStateChanged = NULL,
};

result_t hal_wifi_init(const config_wifi_t *config)
{
    if (!config) return RESULT_INVALID_PARAM;
    memcpy(&s_config, config, sizeof(config_wifi_t));

    int ret = RegisterWifiEvent(&s_wifi_callbacks);
    if (ret != WIFI_SUCCESS) {
        LOG_ERROR(TAG, "RegisterWifiEvent failed: %d", ret);
        return RESULT_ERROR;
    }

    WifiDeviceConfig ap_config;
    memset(&ap_config, 0, sizeof(ap_config));
    strncpy(ap_config.ssid, config->ssid, sizeof(ap_config.ssid) - 1);
    strncpy(ap_config.preSharedKey, config->password, sizeof(ap_config.preSharedKey) - 1);
    ap_config.securityType = config->password[0] ? WIFI_SEC_TYPE_PSK : WIFI_SEC_TYPE_OPEN;

    s_initialized = true;
    LOG_INFO(TAG, "WiFi initialized: mode=%d band=%d ssid=%s ap=%s",
             config->mode, config->band, config->ssid, config->ap_ssid);
    return RESULT_OK;
}

result_t hal_wifi_start(void)
{
    if (!s_initialized) return RESULT_ERROR;

    if (s_config.mode == WIFI_MODE_STA || s_config.mode == WIFI_MODE_STA_AP) {
        EnableWifi();
        WifiDeviceConfig config;
        memset(&config, 0, sizeof(config));
        strncpy(config.ssid, s_config.ssid, sizeof(config.ssid) - 1);
        strncpy(config.preSharedKey, s_config.password, sizeof(config.preSharedKey) - 1);
        config.securityType = s_config.password[0] ? WIFI_SEC_TYPE_PSK : WIFI_SEC_TYPE_OPEN;

        int netId = -1;
        AddDeviceConfig(&config, &netId);
        if (netId >= 0) {
            ConnectTo(netId, NULL);
        }
    }

    if (s_config.mode == WIFI_MODE_AP || s_config.mode == WIFI_MODE_STA_AP) {
        hal_wifi_start_ap(s_config.ap_ssid, s_config.ap_password, s_config.ap_channel);
    }

    LOG_INFO(TAG, "WiFi started");
    return RESULT_OK;
}

result_t hal_wifi_stop(void)
{
    if (!s_initialized) return RESULT_ERROR;
    Disconnect();
    DisableWifi();
    s_connected = false;
    s_ap_running = false;
    LOG_INFO(TAG, "WiFi stopped");
    return RESULT_OK;
}

result_t hal_wifi_connect_ap(const char *ssid, const char *password)
{
    if (!s_initialized || !ssid) return RESULT_INVALID_PARAM;

    EnableWifi();

    WifiDeviceConfig config;
    memset(&config, 0, sizeof(config));
    strncpy(config.ssid, ssid, sizeof(config.ssid) - 1);
    if (password) strncpy(config.preSharedKey, password, sizeof(config.preSharedKey) - 1);
    config.securityType = (password && password[0]) ? WIFI_SEC_TYPE_PSK : WIFI_SEC_TYPE_OPEN;

    int netId = -1;
    AddDeviceConfig(&config, &netId);
    if (netId >= 0) {
        ConnectTo(netId, NULL);
    }

    LOG_INFO(TAG, "Connect to %s: netId=%d", ssid, netId);
    return (netId >= 0) ? RESULT_OK : RESULT_ERROR;
}

result_t hal_wifi_disconnect(void)
{
    if (!s_initialized) return RESULT_ERROR;
    Disconnect();
    s_connected = false;
    LOG_INFO(TAG, "Disconnected");
    if (s_event_cb) s_event_cb("disconnected", s_event_user_data);
    return RESULT_OK;
}

result_t hal_wifi_start_ap(const char *ssid, const char *password, uint8_t channel)
{
    if (!s_initialized || !ssid) return RESULT_INVALID_PARAM;

    HotspotConfig config;
    memset(&config, 0, sizeof(config));
    strncpy(config.ssid, ssid, sizeof(config.ssid) - 1);
    if (password) strncpy(config.preSharedKey, password, sizeof(config.preSharedKey) - 1);
    config.securityType = (password && password[0]) ? WIFI_SEC_TYPE_PSK : WIFI_SEC_TYPE_OPEN;
    config.channel = channel;

    int ret = StartHotspot(&config);
    s_ap_running = (ret == WIFI_SUCCESS);

    LOG_INFO(TAG, "AP started: %s ch=%u ret=%d", ssid, channel, ret);
    return s_ap_running ? RESULT_OK : RESULT_ERROR;
}

result_t hal_wifi_stop_ap(void)
{
    if (!s_initialized) return RESULT_ERROR;
    StopHotspot();
    s_ap_running = false;
    LOG_INFO(TAG, "AP stopped");
    return RESULT_OK;
}

result_t hal_wifi_scan(wifi_scan_cb cb, void *user_data)
{
    if (!s_initialized) return RESULT_ERROR;

    WifiScanConfig scanConfig;
    memset(&scanConfig, 0, sizeof(scanConfig));
    scanConfig.scanMode = WIFI_SCAN_MODE_FAST;

    int ret = StartScan(&scanConfig);
    if (ret != WIFI_SUCCESS) return RESULT_ERROR;

    WifiScanResult *results = NULL;
    uint32_t count = 0;
    GetScanInfos(&results, &count);

    if (cb && results) {
        for (uint32_t i = 0; i < count; i++) {
            wifi_band_t band = (results[i].frequency > 5000) ? WIFI_BAND_5G : WIFI_BAND_2G4;
            cb(results[i].ssid, results[i].rssi, band, user_data);
        }
        FreeScanInfos(results, count);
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
    char ifname[] = "wlan0";
    GetMACAddress(ifname, (uint8_t *)mac);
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
    UnRegisterWifiEvent(&s_wifi_callbacks);
    s_initialized = false;
    s_connected = false;
    s_ap_running = false;
    LOG_INFO(TAG, "WiFi deinitialized");
}

#endif
