#ifdef PLATFORM_WINDOWS

#include "hal/hal_wifi.h"
#include "core/log.h"
#include <string.h>
#include <stdio.h>

#define TAG "HAL_WIFI"

#include <windows.h>

static bool s_initialized = false;
static bool s_connected = false;
static bool s_ap_running = false;
static config_wifi_t s_config;
static char s_ip[16] = "0.0.0.0";

static wifi_event_cb s_event_cb = NULL;
static void *s_event_user_data = NULL;

static result_t run_cmd(const char *cmd, char *out, size_t out_len)
{
    FILE *fp = _popen(cmd, "r");
    if (!fp) return RESULT_ERROR;
    if (out && out_len > 0) {
        size_t n = fread(out, 1, out_len - 1, fp);
        out[n] = '\0';
    }
    _pclose(fp);
    return RESULT_OK;
}

static void xml_escape(const char *in, char *out, size_t out_len)
{
    size_t j = 0;
    for (size_t i = 0; in[i] && j < out_len - 5; i++) {
        switch (in[i]) {
        case '&':  strncpy(out + j, "&amp;", 5); j += 5; break;
        case '<':  strncpy(out + j, "&lt;", 4); j += 4; break;
        case '>':  strncpy(out + j, "&gt;", 4); j += 4; break;
        case '"':  strncpy(out + j, "&quot;", 6); j += 6; break;
        case '\'': strncpy(out + j, "&apos;", 6); j += 6; break;
        default:   out[j++] = in[i]; break;
        }
    }
    out[j] = '\0';
}

result_t hal_wifi_init(const config_wifi_t *config)
{
    if (!config) return RESULT_INVALID_PARAM;
    memcpy(&s_config, config, sizeof(config_wifi_t));
    s_initialized = true;

    char buf[512] = {0};
    run_cmd("netsh wlan show interfaces", buf, sizeof(buf));
    if (strstr(buf, "disconnected") == NULL && strstr(buf, "Connected")) {
        s_connected = true;
        run_cmd("netsh wlan show interfaces | findstr IPv4", s_ip, sizeof(s_ip));
        char *p = strstr(s_ip, ": ");
        if (p) {
            memmove(s_ip, p + 2, strlen(p + 2) + 1);
            char *nl = strchr(s_ip, '\n');
            if (nl) *nl = '\0';
            char *cr = strchr(s_ip, '\r');
            if (cr) *cr = '\0';
        }
    }

    LOG_INFO(TAG, "WiFi initialized: mode=%d band=%d ssid=%s ap=%s ip=%s",
             config->mode, config->band, config->ssid, config->ap_ssid, s_ip);
    return RESULT_OK;
}

result_t hal_wifi_start(void)
{
    if (!s_initialized) return RESULT_ERROR;

    if (s_config.mode == WIFI_MODE_STA || s_config.mode == WIFI_MODE_STA_AP) {
        if (s_config.ssid[0]) {
            char cmd[256];
            snprintf(cmd, sizeof(cmd), "netsh wlan connect name=\"%s\"", s_config.ssid);
            run_cmd(cmd, NULL, 0);
            Sleep(3000);
            char buf[256] = {0};
            run_cmd("netsh wlan show interfaces | findstr State", buf, sizeof(buf));
            if (strstr(buf, "connected")) {
                s_connected = true;
                run_cmd("netsh wlan show interfaces | findstr IPv4", s_ip, sizeof(s_ip));
                char *p = strstr(s_ip, ": ");
                if (p) {
                    memmove(s_ip, p + 2, strlen(p + 2) + 1);
                    char *nl = strchr(s_ip, '\n');
                    if (nl) *nl = '\0';
                }
            }
        }
    }

    if (s_config.mode == WIFI_MODE_AP || s_config.mode == WIFI_MODE_STA_AP) {
        hal_wifi_start_ap(s_config.ap_ssid, s_config.ap_password, s_config.ap_channel);
    }

    LOG_INFO(TAG, "WiFi started, connected=%d ip=%s", s_connected, s_ip);
    if (s_event_cb) s_event_cb(s_connected ? "connected" : "disconnected", s_event_user_data);
    return RESULT_OK;
}

result_t hal_wifi_stop(void)
{
    if (!s_initialized) return RESULT_ERROR;
    run_cmd("netsh wlan disconnect", NULL, 0);
    s_connected = false;
    s_ap_running = false;
    LOG_INFO(TAG, "WiFi stopped");
    return RESULT_OK;
}

result_t hal_wifi_connect_ap(const char *ssid, const char *password)
{
    if (!s_initialized || !ssid) return RESULT_INVALID_PARAM;

    if (password && password[0]) {
        char cmd[512];
        snprintf(cmd, sizeof(cmd),
            "netsh wlan add profile filename=\"%%TEMP%%\\wifi_profile.xml\" && "
            "netsh wlan connect name=\"%s\"", ssid);

        char safe_pwd[128];
        xml_escape(password, safe_pwd, sizeof(safe_pwd));

        char xml[1024];
        snprintf(xml, sizeof(xml),
            "<?xml version=\"1.0\"?>\n"
            "<WLANProfile xmlns=\"http://www.microsoft.com/networking/WLAN/profile/v1\">\n"
            "  <name>%s</name>\n"
            "  <SSIDConfig><SSID><name>%s</name></SSID></SSIDConfig>\n"
            "  <connectionType>ESS</connectionType>\n"
            "  <MSM><security><authEncryption>"
            "<authentication>WPA2PSK</authentication>"
            "<encryption>AES</encryption>"
            "</authEncryption>"
            "<sharedKey><keyType>passPhrase</keyType>"
            "<protected>false</protected>"
            "<keyMaterial>%s</keyMaterial></sharedKey>"
            "</security></MSM>\n"
            "</WLANProfile>", ssid, ssid, safe_pwd);

        FILE *f = fopen("wifi_profile.xml", "w");
        if (f) {
            fprintf(f, "%s", xml);
            fclose(f);
            char cmd2[256];
            snprintf(cmd2, sizeof(cmd2), "netsh wlan add profile filename=\"wifi_profile.xml\"");
            run_cmd(cmd2, NULL, 0);
            snprintf(cmd2, sizeof(cmd2), "netsh wlan connect name=\"%s\"", ssid);
            run_cmd(cmd2, NULL, 0);
            remove("wifi_profile.xml");
        }
    } else {
        char cmd[256];
        snprintf(cmd, sizeof(cmd), "netsh wlan connect name=\"%s\"", ssid);
        run_cmd(cmd, NULL, 0);
    }

    Sleep(3000);
    char buf[256] = {0};
    run_cmd("netsh wlan show interfaces | findstr State", buf, sizeof(buf));
    s_connected = strstr(buf, "connected") != NULL;

    if (s_connected) {
        run_cmd("netsh wlan show interfaces | findstr IPv4", s_ip, sizeof(s_ip));
        char *p = strstr(s_ip, ": ");
        if (p) {
            memmove(s_ip, p + 2, strlen(p + 2) + 1);
            char *nl = strchr(s_ip, '\n');
            if (nl) *nl = '\0';
            char *cr = strchr(s_ip, '\r');
            if (cr) *cr = '\0';
        }
    }

    LOG_INFO(TAG, "Connect to %s: %s ip=%s", ssid, s_connected ? "OK" : "FAIL", s_ip);
    if (s_event_cb) s_event_cb(s_connected ? "connected" : "disconnected", s_event_user_data);
    return s_connected ? RESULT_OK : RESULT_ERROR;
}

result_t hal_wifi_disconnect(void)
{
    if (!s_initialized) return RESULT_ERROR;
    run_cmd("netsh wlan disconnect", NULL, 0);
    s_connected = false;
    LOG_INFO(TAG, "Disconnected");
    if (s_event_cb) s_event_cb("disconnected", s_event_user_data);
    return RESULT_OK;
}

result_t hal_wifi_start_ap(const char *ssid, const char *password, uint8_t channel)
{
    if (!s_initialized || !ssid) return RESULT_INVALID_PARAM;

    char xml[1024];
    snprintf(xml, sizeof(xml),
        "<?xml version=\"1.0\"?>\n"
        "<WLANProfile xmlns=\"http://www.microsoft.com/networking/WLAN/profile/v1\">\n"
        "  <name>%s</name>\n"
        "  <SSIDConfig><SSID><name>%s</name></SSID></SSIDConfig>\n"
        "  <connectionType>IBSS</connectionType>\n"
        "  <MSM><security><authEncryption>"
        "<authentication>%s</authentication>"
        "<encryption>%s</encryption>"
        "</authEncryption>"
        "%s"
        "</security></MSM>\n"
        "</WLANProfile>",
        ssid, ssid,
        password && password[0] ? "WPA2PSK" : "open",
        password && password[0] ? "AES" : "none",
        password && password[0]
            ? "<sharedKey><keyType>passPhrase</keyType><protected>false</protected>"
              "<keyMaterial>%s</keyMaterial></sharedKey>"
            : "",
        password && password[0] ? password : "");

    FILE *f = fopen("ap_profile.xml", "w");
    if (f) {
        fprintf(f, "%s", xml);
        fclose(f);
        run_cmd("netsh wlan add profile filename=\"ap_profile.xml\"", NULL, 0);
        remove("ap_profile.xml");
    }

    s_ap_running = true;
    LOG_INFO(TAG, "AP started: %s", ssid);
    if (s_event_cb) s_event_cb("ap_started", s_event_user_data);
    return RESULT_OK;
}

result_t hal_wifi_stop_ap(void)
{
    if (!s_initialized) return RESULT_ERROR;
    s_ap_running = false;
    LOG_INFO(TAG, "AP stopped");
    return RESULT_OK;
}

result_t hal_wifi_scan(wifi_scan_cb cb, void *user_data)
{
    if (!s_initialized) return RESULT_ERROR;

    char buf[4096] = {0};
    run_cmd("netsh wlan show networks mode=bssid", buf, sizeof(buf));

    if (cb) {
        char *p = buf;
        while ((p = strstr(p, "SSID ")) != NULL) {
            char ssid[64] = {0};
            if (sscanf(p, "SSID %*d : %63[^\n\r]", ssid) == 1) {
                cb(ssid, -50, WIFI_BAND_2G4, user_data);
            }
            p++;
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
    UUID uuid;
    UuidCreate(&uuid);
    snprintf(mac, len, "02:%02X:%02X:%02X:%02X:%02X",
             uuid.Data4[0], uuid.Data4[1], uuid.Data4[2],
             uuid.Data4[3], uuid.Data4[4], uuid.Data4[5]);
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
    run_cmd("netsh wlan disconnect", NULL, 0);
    s_initialized = false;
    s_connected = false;
    s_ap_running = false;
    LOG_INFO(TAG, "WiFi deinitialized");
}

#endif
