#ifdef PLATFORM_LINUX

#include "hal/hal_wifi.h"
#include "core/log.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <linux/wireless.h>
#include <linux/if_ether.h>

#define TAG "HAL_WIFI"

static bool s_initialized = false;
static bool s_connected = false;
static bool s_ap_running = false;
static config_wifi_t s_config;
static int s_sock = -1;
static char s_ifname[16] = "wlan0";
static char s_ip[16] = "0.0.0.0";

static wifi_event_cb s_event_cb = NULL;
static void *s_event_user_data = NULL;

static result_t wpa_ctrl(const char *cmd, char *reply, size_t reply_len)
{
    FILE *fp = popen(cmd, "r");
    if (!fp) return RESULT_ERROR;
    if (reply && reply_len > 0) {
        size_t n = fread(reply, 1, reply_len - 1, fp);
        reply[n] = '\0';
    }
    pclose(fp);
    return RESULT_OK;
}

static void sanitize_shell_arg(const char *in, char *out, size_t out_len)
{
    size_t j = 0;
    for (size_t i = 0; in[i] && j < out_len - 2; i++) {
        char c = in[i];
        if (c == '\'' || c == '"' || c == '`' || c == '$' || c == '\\' ||
            c == ';' || c == '|' || c == '&' || c == '(' || c == ')' ||
            c == '{' || c == '}' || c == '<' || c == '>' || c == '\n') {
            if (j < out_len - 2) {
                out[j++] = '\\';
                out[j++] = c;
            }
        } else {
            out[j++] = c;
        }
    }
    out[j] = '\0';
}

static result_t detect_interface(void)
{
    FILE *fp = popen("ls /sys/class/net/ | grep -E 'wlan|wlp|wlx'", "r");
    if (fp) {
        if (fgets(s_ifname, sizeof(s_ifname), fp)) {
            char *nl = strchr(s_ifname, '\n');
            if (nl) *nl = '\0';
        }
        pclose(fp);
    }

    s_sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (s_sock < 0) {
        LOG_ERROR(TAG, "Cannot create socket");
        return RESULT_ERROR;
    }

    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, s_ifname, IFNAMSIZ - 1);
    if (ioctl(s_sock, SIOCGIFADDR, &ifr) == 0) {
        struct sockaddr_in *addr = (struct sockaddr_in *)&ifr.ifr_addr;
        inet_ntop(AF_INET, &addr->sin_addr, s_ip, sizeof(s_ip));
        s_connected = true;
    }

    return RESULT_OK;
}

result_t hal_wifi_init(const config_wifi_t *config)
{
    if (!config) return RESULT_INVALID_PARAM;
    memcpy(&s_config, config, sizeof(config_wifi_t));

    detect_interface();

    s_initialized = true;
    LOG_INFO(TAG, "WiFi initialized: mode=%d band=%d ssid=%s ap=%s if=%s ip=%s",
             config->mode, config->band, config->ssid, config->ap_ssid, s_ifname, s_ip);
    return RESULT_OK;
}

result_t hal_wifi_start(void)
{
    if (!s_initialized) return RESULT_ERROR;

    if (s_config.mode == WIFI_MODE_STA || s_config.mode == WIFI_MODE_STA_AP) {
        if (s_config.ssid[0]) {
            char safe_ssid[64] = {0};
            char safe_pass[64] = {0};
            sanitize_shell_arg(s_config.ssid, safe_ssid, sizeof(safe_ssid));
            sanitize_shell_arg(s_config.password, safe_pass, sizeof(safe_pass));

            char cmd[512];
            snprintf(cmd, sizeof(cmd),
                "wpa_cli -i %s set_network 0 ssid '\"%s\"' && "
                "wpa_cli -i %s set_network 0 psk '\"%s\"' && "
                "wpa_cli -i %s enable_network 0 && "
                "wpa_cli -i %s select_network 0",
                s_ifname, safe_ssid, s_ifname, safe_pass,
                s_ifname, s_ifname);
            wpa_ctrl(cmd, NULL, 0);
            sleep(3);

            struct ifreq ifr;
            memset(&ifr, 0, sizeof(ifr));
            strncpy(ifr.ifr_name, s_ifname, IFNAMSIZ - 1);
            if (ioctl(s_sock, SIOCGIFADDR, &ifr) == 0) {
                struct sockaddr_in *addr = (struct sockaddr_in *)&ifr.ifr_addr;
                inet_ntop(AF_INET, &addr->sin_addr, s_ip, sizeof(s_ip));
                s_connected = true;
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
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "wpa_cli -i %s disconnect", s_ifname);
    wpa_ctrl(cmd, NULL, 0);
    s_connected = false;
    s_ap_running = false;
    LOG_INFO(TAG, "WiFi stopped");
    return RESULT_OK;
}

result_t hal_wifi_connect_ap(const char *ssid, const char *password)
{
    if (!s_initialized || !ssid) return RESULT_INVALID_PARAM;

    char safe_ssid[64] = {0};
    char safe_pass[64] = {0};
    sanitize_shell_arg(ssid, safe_ssid, sizeof(safe_ssid));
    if (password) sanitize_shell_arg(password, safe_pass, sizeof(safe_pass));

    char cmd[512];
    if (password && password[0]) {
        snprintf(cmd, sizeof(cmd),
            "wpa_cli -i %s remove_network all && "
            "wpa_cli -i %s add_network && "
            "wpa_cli -i %s set_network 0 ssid '\"%s\"' && "
            "wpa_cli -i %s set_network 0 psk '\"%s\"' && "
            "wpa_cli -i %s enable_network 0 && "
            "wpa_cli -i %s select_network 0",
            s_ifname, s_ifname, s_ifname, safe_ssid,
            s_ifname, safe_pass, s_ifname, s_ifname);
    } else {
        snprintf(cmd, sizeof(cmd),
            "wpa_cli -i %s remove_network all && "
            "wpa_cli -i %s add_network && "
            "wpa_cli -i %s set_network 0 ssid '\"%s\"' && "
            "wpa_cli -i %s set_network 0 key_mgmt NONE && "
            "wpa_cli -i %s enable_network 0 && "
            "wpa_cli -i %s select_network 0",
            s_ifname, s_ifname, s_ifname, safe_ssid,
            s_ifname, s_ifname, s_ifname);
    }
    wpa_ctrl(cmd, NULL, 0);

    sleep(3);

    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, s_ifname, IFNAMSIZ - 1);
    s_connected = (ioctl(s_sock, SIOCGIFADDR, &ifr) == 0);
    if (s_connected) {
        struct sockaddr_in *addr = (struct sockaddr_in *)&ifr.ifr_addr;
        inet_ntop(AF_INET, &addr->sin_addr, s_ip, sizeof(s_ip));
    }

    LOG_INFO(TAG, "Connect to %s: %s ip=%s", ssid, s_connected ? "OK" : "FAIL", s_ip);
    if (s_event_cb) s_event_cb(s_connected ? "connected" : "disconnected", s_event_user_data);
    return s_connected ? RESULT_OK : RESULT_ERROR;
}

result_t hal_wifi_disconnect(void)
{
    if (!s_initialized) return RESULT_ERROR;
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "wpa_cli -i %s disconnect", s_ifname);
    wpa_ctrl(cmd, NULL, 0);
    s_connected = false;
    LOG_INFO(TAG, "Disconnected");
    if (s_event_cb) s_event_cb("disconnected", s_event_user_data);
    return RESULT_OK;
}

result_t hal_wifi_start_ap(const char *ssid, const char *password, uint8_t channel)
{
    if (!s_initialized || !ssid) return RESULT_INVALID_PARAM;

    char cmd[1024];
    snprintf(cmd, sizeof(cmd),
        "hostapd_cli -i %s disable && "
        "iw dev %s set type __ap && "
        "ip link set %s up && "
        "ip addr add 192.168.4.1/24 dev %s && "
        "dnsmasq --interface=%s --dhcp-range=192.168.4.2,192.168.4.20,255.255.255.0,12h &",
        s_ifname, s_ifname, s_ifname, s_ifname, s_ifname);
    wpa_ctrl(cmd, NULL, 0);

    s_ap_running = true;
    LOG_INFO(TAG, "AP started: %s ch=%u", ssid, channel);
    if (s_event_cb) s_event_cb("ap_started", s_event_user_data);
    return RESULT_OK;
}

result_t hal_wifi_stop_ap(void)
{
    if (!s_initialized) return RESULT_ERROR;
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "killall dnsmasq; iw dev %s set type managed", s_ifname);
    wpa_ctrl(cmd, NULL, 0);
    s_ap_running = false;
    LOG_INFO(TAG, "AP stopped");
    return RESULT_OK;
}

result_t hal_wifi_scan(wifi_scan_cb cb, void *user_data)
{
    if (!s_initialized) return RESULT_ERROR;

    char cmd[128];
    snprintf(cmd, sizeof(cmd), "wpa_cli -i %s scan_results", s_ifname);
    char buf[4096] = {0};
    wpa_ctrl(cmd, buf, sizeof(buf));

    if (cb) {
        char *line = strtok(buf, "\n");
        while (line) {
            char bssid[18] = {0}, flags[128] = {0}, ssid[64] = {0};
            int freq;
            if (sscanf(line, "%17s %d %128s %63[^\n\r]", bssid, &freq, flags, ssid) >= 3) {
                if (ssid[0]) {
                    wifi_band_t band = (freq > 5000) ? WIFI_BAND_5G : WIFI_BAND_2G4;
                    int8_t rssi = -50;
                    cb(ssid, rssi, band, user_data);
                }
            }
            line = strtok(NULL, "\n");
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

    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, s_ifname, IFNAMSIZ - 1);
    if (ioctl(s_sock, SIOCGIFHWADDR, &ifr) == 0) {
        unsigned char *hw = (unsigned char *)ifr.ifr_hwaddr.sa_data;
        snprintf(mac, len, "%02X:%02X:%02X:%02X:%02X:%02X",
                 hw[0], hw[1], hw[2], hw[3], hw[4], hw[5]);
    } else {
        strncpy(mac, "00:00:00:00:00:00", len - 1);
    }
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
    if (s_sock >= 0) { close(s_sock); s_sock = -1; }
    s_initialized = false;
    s_connected = false;
    s_ap_running = false;
    LOG_INFO(TAG, "WiFi deinitialized");
}

#endif
