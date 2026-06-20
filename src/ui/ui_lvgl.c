#ifdef LVGL_ENABLED
#if LVGL_ENABLED

#include "ui/ui.h"
#include "ui/ui_display.h"
#include "ui/ui_input.h"
#include "core/log.h"
#include "core/event_bus.h"
#include "core/config.h"

#define TAG "UI_LVGL"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include "lvgl.h"
#include "lvgl_tick.h"

#define COLOR_BG        0x1a1a2e
#define COLOR_CARD      0x16213e
#define COLOR_CARD_ALT  0x1f2b47
#define COLOR_ACCENT    0xe94560
#define COLOR_SUCCESS   0x16c79a
#define COLOR_WARNING   0xf5a623
#define COLOR_ERROR     0xe94560
#define COLOR_INFO      0x4da6ff
#define COLOR_TEXT      0xeeeeee
#define COLOR_TEXT_DIM  0x888899
#define COLOR_BORDER   0x2a2a4e

#define HEADER_H        30
#define NAV_H           36
#define CONTENT_H       (LCD_HEIGHT - HEADER_H - NAV_H)

#define MAX_DEVICES     8
#define MAX_ALERTS      8

typedef struct {
    uint32_t id;
    char     name[32];
    uint8_t  state;
    uint32_t error_count;
} ui_dev_info_t;

typedef struct {
    uint32_t id;
    uint8_t  level;
    uint8_t  state;
    char     message[64];
} ui_alert_info_t;

static lv_display_t *s_display;
static lv_indev_t   *s_indev;

static lv_color_t s_buf1[LCD_WIDTH * LCD_HEIGHT / 10];
static lv_color_t s_buf2[LCD_WIDTH * LCD_HEIGHT / 10];

static lv_obj_t *s_header_title;
static lv_obj_t *s_nav_btns[UI_PAGE_MAX];
static lv_obj_t *s_nav_labels[UI_PAGE_MAX];
static lv_obj_t *s_pages[UI_PAGE_MAX];

static lv_obj_t *s_home_version;
static lv_obj_t *s_home_module_leds[6];
static lv_obj_t *s_home_uptime;
static lv_obj_t *s_home_progress;
static lv_obj_t *s_home_progress_label;

static lv_obj_t *s_device_count_label;
static lv_obj_t *s_device_table;

static lv_obj_t *s_alert_count_label;
static lv_obj_t *s_alert_table;

static lv_obj_t *s_dd_baud;
static lv_obj_t *s_dd_databits;
static lv_obj_t *s_dd_stopbits;
static lv_obj_t *s_dd_parity;
static lv_obj_t *s_sw_flowctl;
static lv_obj_t *s_dd_interface;
static lv_obj_t *s_ta_depin;
static lv_obj_t *s_ta_ip;
static lv_obj_t *s_ta_port;
static lv_obj_t *s_ta_devname;
static lv_obj_t *s_dd_ble_mode;
static lv_obj_t *s_ta_svc_uuid;
static lv_obj_t *s_ta_tx_uuid;
static lv_obj_t *s_ta_rx_uuid;
static lv_obj_t *s_ta_mtu;
static lv_obj_t *s_ta_adv_int;

static lv_obj_t *s_dd_wifi_mode;
static lv_obj_t *s_dd_wifi_band;
static lv_obj_t *s_ta_wifi_ssid;
static lv_obj_t *s_ta_wifi_pass;
static lv_obj_t *s_ta_ap_ssid;
static lv_obj_t *s_ta_ap_pass;
static lv_obj_t *s_dd_wifi_proto;
static lv_obj_t *s_ta_ap_channel;
static lv_obj_t *s_ta_ap_maxconn;

static lv_obj_t *s_dd_log_level;
static lv_obj_t *s_sw_log_console;
static lv_obj_t *s_sw_log_file;
static lv_obj_t *s_sw_log_uart;
static lv_obj_t *s_ta_log_filepath;
static lv_obj_t *s_ta_log_maxsize;
static lv_obj_t *s_ta_log_uart_port;
static lv_obj_t *s_ta_log_uart_baud;
static lv_obj_t *s_sw_log_timestamp;
static lv_obj_t *s_sw_log_module;
static lv_obj_t *s_ta_maxhist;
static lv_obj_t *s_ta_maxhandler;
static lv_obj_t *s_ta_maxdev;
static lv_obj_t *s_ta_maxframe;
static lv_obj_t *s_ta_width;
static lv_obj_t *s_ta_height;
static lv_obj_t *s_dd_depth;
static lv_obj_t *s_dd_theme;

static lv_style_t s_style_btn_normal;
static lv_style_t s_style_btn_active;

static lv_timer_t *s_update_timer;

static int s_current_page = UI_PAGE_HOME;
static bool s_ui_running = true;

static uint32_t s_uptime_counter = 0;
static uint8_t  s_progress_val = 0;

static ui_dev_info_t  s_devices[MAX_DEVICES];
static uint32_t       s_device_count = 0;

static ui_alert_info_t s_alerts[MAX_ALERTS];
static uint32_t        s_alert_count = 0;
static uint32_t        s_active_alert_count = 0;

static const char *s_module_names[] = {"Alert", "Device", "Comm", "Proto", "Store", "UI"};
static const char *s_state_names[] = {"Offline", "Idle", "Running", "Error", "Maint"};
static const char *s_level_names[] = {"Info", "Warning", "Critical", "Emerg"};

static const char *s_baud_options = "9600\n19200\n38400\n57600\n115200\n230400\n460800\n921600";
static const uint32_t s_baud_values[] = {9600, 19200, 38400, 57600, 115200, 230400, 460800, 921600};
static const char *s_databits_options = "7\n8";
static const char *s_stopbits_options = "1\n2";
static const char *s_parity_options = "None\nEven\nOdd";

static void nav_btn_click_cb(lv_event_t *e);
static void ui_lvgl_update_cb(lv_timer_t *timer);

static void ui_lvgl_flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *color_p)
{
    (void)disp;
    ui_display_flush(area->x1, area->y1, area->x2, area->y2, color_p);
    lv_display_flush_ready(disp);
}

static void ui_lvgl_indev_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    int16_t x, y;
    bool pressed;
    ui_input_read(&x, &y, &pressed);
    if (pressed) {
        data->state = LV_INDEV_STATE_PRESSED;
        data->point.x = x;
        data->point.y = y;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

static void switch_page(int page)
{
    if (page == s_current_page || page < 0 || page >= UI_PAGE_MAX) return;

    lv_obj_add_flag(s_pages[s_current_page], LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(s_pages[page], LV_OBJ_FLAG_HIDDEN);

    lv_obj_remove_style_all(s_nav_btns[s_current_page]);
    lv_obj_add_style(s_nav_btns[s_current_page], &s_style_btn_normal, 0);
    lv_obj_set_style_text_color(s_nav_labels[s_current_page], lv_color_hex(COLOR_TEXT_DIM), 0);

    lv_obj_remove_style_all(s_nav_btns[page]);
    lv_obj_add_style(s_nav_btns[page], &s_style_btn_active, 0);
    lv_obj_set_style_text_color(s_nav_labels[page], lv_color_hex(0xffffff), 0);

    s_current_page = page;

    switch (page) {
    case UI_PAGE_HOME:    ui_page_home_update(); break;
    case UI_PAGE_DEVICE:  ui_page_device_update(); break;
    case UI_PAGE_ALERT:   ui_page_alert_update(); break;
    case UI_PAGE_SETTINGS: break;
    default: break;
    }
}

static void nav_btn_click_cb(lv_event_t *e)
{
    int page = (int)(intptr_t)lv_event_get_user_data(e);
    switch_page(page);
}

static void add_demo_devices(void)
{
    s_device_count = 4;
    s_devices[0] = (ui_dev_info_t){1, "Temp Sensor", 2, 0};
    s_devices[1] = (ui_dev_info_t){2, "Humidity", 1, 0};
    s_devices[2] = (ui_dev_info_t){3, "Actuator A", 3, 2};
    s_devices[3] = (ui_dev_info_t){4, "Gateway", 0, 0};
}

static void add_demo_alerts(void)
{
    s_alert_count = 3;
    s_active_alert_count = 1;
    s_alerts[0] = (ui_alert_info_t){1, 2, 0, "Temp above 80C"};
    s_alerts[1] = (ui_alert_info_t){2, 1, 1, "Comm delay > 500ms"};
    s_alerts[2] = (ui_alert_info_t){3, 0, 2, "Sensor reconnected"};
}

static lv_obj_t *make_card(lv_obj_t *parent, int height)
{
    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_remove_style_all(card);
    lv_obj_set_width(card, LCD_WIDTH - 8);
    lv_obj_set_height(card, height);
    lv_obj_set_style_bg_color(card, lv_color_hex(COLOR_CARD), 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(card, 4, 0);
    lv_obj_set_style_pad_all(card, 4, 0);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    return card;
}

static lv_obj_t *make_row(lv_obj_t *parent, int y, int height)
{
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, LCD_WIDTH - 16, height);
    lv_obj_align(row, LV_ALIGN_TOP_MID, 0, y);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);
    return row;
}

static lv_obj_t *make_label(lv_obj_t *parent, const char *text, bool dim)
{
    lv_obj_t *lbl = lv_label_create(parent);
    lv_label_set_text(lbl, text);
    lv_obj_set_style_text_color(lbl, lv_color_hex(dim ? COLOR_TEXT_DIM : COLOR_TEXT), 0);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
    return lbl;
}

static void on_apply_click(lv_event_t *e)
{
    (void)e;
    config_uart_t uart;
    memset(&uart, 0, sizeof(uart));
    uart.baudrate = s_baud_values[lv_dropdown_get_selected(s_dd_baud)];
    uart.data_bits = (uint8_t)(7 + lv_dropdown_get_selected(s_dd_databits));
    uart.stop_bits = (uint8_t)(1 + lv_dropdown_get_selected(s_dd_stopbits));
    uart.parity = (uint8_t)lv_dropdown_get_selected(s_dd_parity);
    uart.flow_control = lv_obj_has_state(s_sw_flowctl, LV_STATE_CHECKED);
    uart.interface_type = (uart_interface_t)lv_dropdown_get_selected(s_dd_interface);
    uart.de_pin = (uint8_t)atoi(lv_textarea_get_text(s_ta_depin));
    config_set_uart(&uart);

    config_network_t net;
    memset(&net, 0, sizeof(net));
    strncpy(net.ip, lv_textarea_get_text(s_ta_ip), sizeof(net.ip) - 1);
    net.port = (uint16_t)atoi(lv_textarea_get_text(s_ta_port));
    config_set_network(&net);

    config_ble_t ble;
    memset(&ble, 0, sizeof(ble));
    strncpy(ble.device_name, lv_textarea_get_text(s_ta_devname), sizeof(ble.device_name) - 1);
    ble.mode = (ble_mode_t)lv_dropdown_get_selected(s_dd_ble_mode);
    strncpy(ble.service_uuid, lv_textarea_get_text(s_ta_svc_uuid), sizeof(ble.service_uuid) - 1);
    strncpy(ble.tx_uuid, lv_textarea_get_text(s_ta_tx_uuid), sizeof(ble.tx_uuid) - 1);
    strncpy(ble.rx_uuid, lv_textarea_get_text(s_ta_rx_uuid), sizeof(ble.rx_uuid) - 1);
    ble.mtu_size = (uint16_t)atoi(lv_textarea_get_text(s_ta_mtu));
    ble.adv_interval = (uint16_t)atoi(lv_textarea_get_text(s_ta_adv_int));
    if (ble.mtu_size < 23) ble.mtu_size = 23;
    if (ble.mtu_size > 517) ble.mtu_size = 517;
    config_set_ble(&ble);

    config_wifi_t wifi;
    memset(&wifi, 0, sizeof(wifi));
    wifi.mode = (wifi_mode_t)lv_dropdown_get_selected(s_dd_wifi_mode);
    wifi.band = (wifi_band_t)lv_dropdown_get_selected(s_dd_wifi_band);
    strncpy(wifi.ssid, lv_textarea_get_text(s_ta_wifi_ssid), sizeof(wifi.ssid) - 1);
    strncpy(wifi.password, lv_textarea_get_text(s_ta_wifi_pass), sizeof(wifi.password) - 1);
    strncpy(wifi.ap_ssid, lv_textarea_get_text(s_ta_ap_ssid), sizeof(wifi.ap_ssid) - 1);
    strncpy(wifi.ap_password, lv_textarea_get_text(s_ta_ap_pass), sizeof(wifi.ap_password) - 1);
    wifi.default_protocol = (wifi_protocol_t)lv_dropdown_get_selected(s_dd_wifi_proto);
    wifi.ap_channel = (uint8_t)atoi(lv_textarea_get_text(s_ta_ap_channel));
    wifi.ap_max_conn = (uint16_t)atoi(lv_textarea_get_text(s_ta_ap_maxconn));
    if (wifi.ap_channel < 1) wifi.ap_channel = 1;
    if (wifi.ap_channel > 13) wifi.ap_channel = 13;
    if (wifi.ap_max_conn < 1) wifi.ap_max_conn = 1;
    if (wifi.ap_max_conn > 10) wifi.ap_max_conn = 10;
    config_set_wifi(&wifi);

    config_log_t log_cfg;
    memset(&log_cfg, 0, sizeof(log_cfg));
    log_cfg.level = (uint8_t)lv_dropdown_get_selected(s_dd_log_level);
    log_cfg.targets = 0;
    if (lv_obj_has_state(s_sw_log_console, LV_STATE_CHECKED)) log_cfg.targets |= 0x01;
    if (lv_obj_has_state(s_sw_log_file, LV_STATE_CHECKED)) log_cfg.targets |= 0x02;
    if (lv_obj_has_state(s_sw_log_uart, LV_STATE_CHECKED)) log_cfg.targets |= 0x04;
    strncpy(log_cfg.file_path, lv_textarea_get_text(s_ta_log_filepath), sizeof(log_cfg.file_path) - 1);
    log_cfg.file_max_size = (uint32_t)atoi(lv_textarea_get_text(s_ta_log_maxsize)) * 1024;
    log_cfg.uart_port = (uint8_t)atoi(lv_textarea_get_text(s_ta_log_uart_port));
    log_cfg.uart_baudrate = (uint32_t)atoi(lv_textarea_get_text(s_ta_log_uart_baud));
    log_cfg.show_timestamp = lv_obj_has_state(s_sw_log_timestamp, LV_STATE_CHECKED);
    log_cfg.show_module = lv_obj_has_state(s_sw_log_module, LV_STATE_CHECKED);
    if (log_cfg.file_max_size < 1024) log_cfg.file_max_size = 1024;
    config_set_log(&log_cfg);

    config_alert_t al;
    al.max_history = (uint32_t)atoi(lv_textarea_get_text(s_ta_maxhist));
    al.max_handlers = (uint32_t)atoi(lv_textarea_get_text(s_ta_maxhandler));
    if (al.max_history < 1) al.max_history = 1;
    if (al.max_handlers < 1) al.max_handlers = 1;
    config_set_alert(&al);

    config_device_t dev;
    dev.max_count = (uint32_t)atoi(lv_textarea_get_text(s_ta_maxdev));
    dev.name_len = 32;
    if (dev.max_count < 1) dev.max_count = 1;
    config_set_device(&dev);

    config_protocol_t proto;
    proto.max_frame_size = (uint32_t)atoi(lv_textarea_get_text(s_ta_maxframe));
    proto.max_protos = 8;
    if (proto.max_frame_size < 64) proto.max_frame_size = 64;
    config_set_protocol(&proto);

    config_display_t disp;
    disp.screen_width = (uint16_t)atoi(lv_textarea_get_text(s_ta_width));
    disp.screen_height = (uint16_t)atoi(lv_textarea_get_text(s_ta_height));
    if (disp.screen_width < 160) disp.screen_width = 160;
    if (disp.screen_height < 120) disp.screen_height = 120;
    disp.color_depth = (uint8_t[]){8, 16, 24, 32}[lv_dropdown_get_selected(s_dd_depth)];
    disp.theme = (uint8_t)lv_dropdown_get_selected(s_dd_theme);
    config_set_display(&disp);

    lv_obj_t *msg = (lv_obj_t *)lv_event_get_user_data(e);
    if (msg) {
        lv_label_set_text(msg, "Saved!");
        lv_obj_set_style_text_color(msg, lv_color_hex(COLOR_SUCCESS), 0);
    }
}

static void on_reset_click(lv_event_t *e)
{
    (void)e;
    config_reset_defaults();
    const app_config_t *cfg = config_get();

    lv_dropdown_set_selected(s_dd_baud, 4);
    lv_dropdown_set_selected(s_dd_databits, 1);
    lv_dropdown_set_selected(s_dd_stopbits, 0);
    lv_dropdown_set_selected(s_dd_parity, 0);
    lv_obj_clear_state(s_sw_flowctl, LV_STATE_CHECKED);
    lv_dropdown_set_selected(s_dd_interface, cfg->uart.interface_type);
    char buf[16];
    snprintf(buf, sizeof(buf), "%u", (unsigned)cfg->uart.de_pin);
    lv_textarea_set_text(s_ta_depin, buf);
    lv_textarea_set_text(s_ta_ip, cfg->network.ip);
    snprintf(buf, sizeof(buf), "%u", (unsigned)cfg->network.port);
    lv_textarea_set_text(s_ta_port, buf);
    lv_textarea_set_text(s_ta_devname, cfg->ble.device_name);
    lv_dropdown_set_selected(s_dd_ble_mode, cfg->ble.mode);
    lv_textarea_set_text(s_ta_svc_uuid, cfg->ble.service_uuid);
    lv_textarea_set_text(s_ta_tx_uuid, cfg->ble.tx_uuid);
    lv_textarea_set_text(s_ta_rx_uuid, cfg->ble.rx_uuid);
    snprintf(buf, sizeof(buf), "%u", (unsigned)cfg->ble.mtu_size);
    lv_textarea_set_text(s_ta_mtu, buf);
    snprintf(buf, sizeof(buf), "%u", (unsigned)cfg->ble.adv_interval);
    lv_textarea_set_text(s_ta_adv_int, buf);
    lv_dropdown_set_selected(s_dd_wifi_mode, cfg->wifi.mode);
    lv_dropdown_set_selected(s_dd_wifi_band, cfg->wifi.band);
    lv_textarea_set_text(s_ta_wifi_ssid, cfg->wifi.ssid);
    lv_textarea_set_text(s_ta_wifi_pass, cfg->wifi.password);
    lv_textarea_set_text(s_ta_ap_ssid, cfg->wifi.ap_ssid);
    lv_textarea_set_text(s_ta_ap_pass, cfg->wifi.ap_password);
    lv_dropdown_set_selected(s_dd_wifi_proto, cfg->wifi.default_protocol);
    snprintf(buf, sizeof(buf), "%u", (unsigned)cfg->wifi.ap_channel);
    lv_textarea_set_text(s_ta_ap_channel, buf);
    snprintf(buf, sizeof(buf), "%u", (unsigned)cfg->wifi.ap_max_conn);
    lv_textarea_set_text(s_ta_ap_maxconn, buf);
    lv_dropdown_set_selected(s_dd_log_level, cfg->log.level);
    if (cfg->log.targets & 0x01) lv_obj_add_state(s_sw_log_console, LV_STATE_CHECKED);
    else lv_obj_clear_state(s_sw_log_console, LV_STATE_CHECKED);
    if (cfg->log.targets & 0x02) lv_obj_add_state(s_sw_log_file, LV_STATE_CHECKED);
    else lv_obj_clear_state(s_sw_log_file, LV_STATE_CHECKED);
    if (cfg->log.targets & 0x04) lv_obj_add_state(s_sw_log_uart, LV_STATE_CHECKED);
    else lv_obj_clear_state(s_sw_log_uart, LV_STATE_CHECKED);
    lv_textarea_set_text(s_ta_log_filepath, cfg->log.file_path);
    snprintf(buf, sizeof(buf), "%u", (unsigned)(cfg->log.file_max_size / 1024));
    lv_textarea_set_text(s_ta_log_maxsize, buf);
    snprintf(buf, sizeof(buf), "%u", (unsigned)cfg->log.uart_port);
    lv_textarea_set_text(s_ta_log_uart_port, buf);
    snprintf(buf, sizeof(buf), "%u", (unsigned)cfg->log.uart_baudrate);
    lv_textarea_set_text(s_ta_log_uart_baud, buf);
    if (cfg->log.show_timestamp) lv_obj_add_state(s_sw_log_timestamp, LV_STATE_CHECKED);
    else lv_obj_clear_state(s_sw_log_timestamp, LV_STATE_CHECKED);
    if (cfg->log.show_module) lv_obj_add_state(s_sw_log_module, LV_STATE_CHECKED);
    else lv_obj_clear_state(s_sw_log_module, LV_STATE_CHECKED);
    snprintf(buf, sizeof(buf), "%" PRIu32 "", cfg->alert.max_history);
    lv_textarea_set_text(s_ta_maxhist, buf);
    snprintf(buf, sizeof(buf), "%" PRIu32 "", cfg->alert.max_handlers);
    lv_textarea_set_text(s_ta_maxhandler, buf);
    snprintf(buf, sizeof(buf), "%" PRIu32 "", cfg->device.max_count);
    lv_textarea_set_text(s_ta_maxdev, buf);
    snprintf(buf, sizeof(buf), "%" PRIu32 "", cfg->protocol.max_frame_size);
    lv_textarea_set_text(s_ta_maxframe, buf);
    snprintf(buf, sizeof(buf), "%u", (unsigned)cfg->display.screen_width);
    lv_textarea_set_text(s_ta_width, buf);
    snprintf(buf, sizeof(buf), "%u", (unsigned)cfg->display.screen_height);
    lv_textarea_set_text(s_ta_height, buf);
    lv_dropdown_set_selected(s_dd_depth, cfg->display.color_depth == 8 ? 0 :
                             cfg->display.color_depth == 16 ? 1 :
                             cfg->display.color_depth == 24 ? 2 : 3);
    lv_dropdown_set_selected(s_dd_theme, cfg->display.theme);

    lv_obj_t *msg = (lv_obj_t *)lv_event_get_user_data(e);
    if (msg) {
        lv_label_set_text(msg, "Defaults restored");
        lv_obj_set_style_text_color(msg, lv_color_hex(COLOR_WARNING), 0);
    }
}

static void create_header(lv_obj_t *parent)
{
    lv_obj_t *hdr = lv_obj_create(parent);
    lv_obj_remove_style_all(hdr);
    lv_obj_set_size(hdr, LCD_WIDTH, HEADER_H);
    lv_obj_align(hdr, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(hdr, lv_color_hex(COLOR_ACCENT), 0);
    lv_obj_set_style_bg_opa(hdr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_hor(hdr, 8, 0);
    lv_obj_clear_flag(hdr, LV_OBJ_FLAG_SCROLLABLE);

    s_header_title = lv_label_create(hdr);
    lv_label_set_text(s_header_title, "Embedded Platform");
    lv_obj_set_style_text_color(s_header_title, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(s_header_title, &lv_font_montserrat_16, 0);
    lv_obj_align(s_header_title, LV_ALIGN_LEFT_MID, 0, 0);
}

static void create_nav(lv_obj_t *parent)
{
    lv_obj_t *nav = lv_obj_create(parent);
    lv_obj_remove_style_all(nav);
    lv_obj_set_size(nav, LCD_WIDTH, NAV_H);
    lv_obj_align(nav, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(nav, lv_color_hex(0x0f0f23), 0);
    lv_obj_set_style_bg_opa(nav, LV_OPA_COVER, 0);
    lv_obj_set_flex_flow(nav, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(nav, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_clear_flag(nav, LV_OBJ_FLAG_SCROLLABLE);

    const char *labels[] = {"Home", "Device", "Alert", "Config"};

    for (int i = 0; i < UI_PAGE_MAX; i++) {
        s_nav_btns[i] = lv_btn_create(nav);
        lv_obj_remove_style_all(s_nav_btns[i]);
        lv_obj_set_size(s_nav_btns[i], 72, 28);
        lv_obj_set_style_radius(s_nav_btns[i], 4, 0);
        lv_obj_set_style_pad_all(s_nav_btns[i], 0, 0);
        lv_obj_add_event_cb(s_nav_btns[i], nav_btn_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);

        s_nav_labels[i] = lv_label_create(s_nav_btns[i]);
        lv_label_set_text(s_nav_labels[i], labels[i]);
        lv_obj_set_style_text_font(s_nav_labels[i], &lv_font_montserrat_14, 0);
        lv_obj_center(s_nav_labels[i]);
    }

    switch_page(UI_PAGE_HOME);
}

static void create_home_page(lv_obj_t *parent)
{
    lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_gap(parent, 4, 0);
    lv_obj_set_style_pad_all(parent, 4, 0);

    lv_obj_t *card = make_card(parent, 30);
    lv_obj_t *lbl = make_label(card, "Platform", true);
    lv_obj_align(lbl, LV_ALIGN_LEFT_MID, 0, 0);
    s_home_version = make_label(card, "Windows", false);
    lv_obj_align(s_home_version, LV_ALIGN_RIGHT_MID, 0, 0);

    card = make_card(parent, 72);
    lbl = make_label(card, "Modules", true);
    lv_obj_align(lbl, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t *grid = lv_obj_create(card);
    lv_obj_remove_style_all(grid);
    lv_obj_set_size(grid, LCD_WIDTH - 16, 46);
    lv_obj_align(grid, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_flex_flow(grid, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_gap(grid, 2, 0);
    lv_obj_set_style_pad_all(grid, 0, 0);
    lv_obj_clear_flag(grid, LV_OBJ_FLAG_SCROLLABLE);

    for (int i = 0; i < 6; i++) {
        lv_obj_t *item = lv_obj_create(grid);
        lv_obj_remove_style_all(item);
        lv_obj_set_size(item, 96, 20);
        lv_obj_set_flex_flow(item, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(item, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_gap(item, 4, 0);
        lv_obj_clear_flag(item, LV_OBJ_FLAG_SCROLLABLE);

        s_home_module_leds[i] = lv_led_create(item);
        lv_obj_set_size(s_home_module_leds[i], 8, 8);
        lv_led_set_color(s_home_module_leds[i], lv_color_hex(COLOR_SUCCESS));
        lv_led_on(s_home_module_leds[i]);

        lbl = lv_label_create(item);
        lv_label_set_text(lbl, s_module_names[i]);
        lv_obj_set_style_text_color(lbl, lv_color_hex(COLOR_TEXT), 0);
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
    }

    card = make_card(parent, 52);
    lv_obj_t *row = make_row(card, 0, 18);
    lbl = make_label(row, "Uptime", true);
    s_home_uptime = make_label(row, "0s", false);
    lv_obj_set_style_text_color(s_home_uptime, lv_color_hex(COLOR_SUCCESS), 0);

    row = make_row(card, 20, 18);
    lbl = make_label(row, "Load", true);
    s_home_progress_label = make_label(row, "0%", false);
    lv_obj_set_style_text_color(s_home_progress_label, lv_color_hex(COLOR_INFO), 0);

    s_home_progress = lv_bar_create(card);
    lv_obj_set_size(s_home_progress, LCD_WIDTH - 20, 10);
    lv_obj_align(s_home_progress, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_bar_set_range(s_home_progress, 0, 100);
    lv_bar_set_value(s_home_progress, 0, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(s_home_progress, lv_color_hex(0x2a2a4e), 0);
    lv_obj_set_style_bg_opa(s_home_progress, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(s_home_progress, lv_color_hex(COLOR_ACCENT), LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(s_home_progress, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_radius(s_home_progress, 2, 0);
    lv_obj_set_style_radius(s_home_progress, 2, LV_PART_INDICATOR);
}

static void create_device_page(lv_obj_t *parent)
{
    lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_gap(parent, 4, 0);
    lv_obj_set_style_pad_all(parent, 4, 0);

    lv_obj_t *card = make_card(parent, CONTENT_H - 8);
    lv_obj_t *row = make_row(card, 0, 20);
    make_label(row, "Devices", true);
    s_device_count_label = make_label(row, "0", false);
    lv_obj_set_style_text_color(s_device_count_label, lv_color_hex(COLOR_INFO), 0);

    s_device_table = lv_table_create(card);
    lv_obj_set_size(s_device_table, LCD_WIDTH - 16, CONTENT_H - 36);
    lv_obj_align(s_device_table, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_table_set_col_cnt(s_device_table, 3);
    lv_table_set_col_width(s_device_table, 0, 110);
    lv_table_set_col_width(s_device_table, 1, 80);
    lv_table_set_col_width(s_device_table, 2, 60);
    lv_table_set_cell_value(s_device_table, 0, 0, "Name");
    lv_table_set_cell_value(s_device_table, 0, 1, "State");
    lv_table_set_cell_value(s_device_table, 0, 2, "Err");
    lv_obj_set_style_text_font(s_device_table, &lv_font_montserrat_14, 0);
    lv_obj_set_style_bg_color(s_device_table, lv_color_hex(COLOR_CARD_ALT), 0);
    lv_obj_set_style_border_color(s_device_table, lv_color_hex(COLOR_BORDER), 0);
    lv_obj_set_style_bg_color(s_device_table, lv_color_hex(COLOR_CARD), LV_PART_ITEMS);
    lv_obj_set_style_text_color(s_device_table, lv_color_hex(COLOR_TEXT), LV_PART_ITEMS);
    lv_obj_set_style_border_color(s_device_table, lv_color_hex(COLOR_BORDER), LV_PART_ITEMS);
    lv_obj_set_style_pad_ver(s_device_table, 2, LV_PART_ITEMS);
    lv_obj_set_style_pad_hor(s_device_table, 4, LV_PART_ITEMS);

    add_demo_devices();
}

static void create_alert_page(lv_obj_t *parent)
{
    lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_gap(parent, 4, 0);
    lv_obj_set_style_pad_all(parent, 4, 0);

    lv_obj_t *card = make_card(parent, CONTENT_H - 8);
    lv_obj_t *row = make_row(card, 0, 20);
    make_label(row, "Alerts", true);
    s_alert_count_label = make_label(row, "0 active", false);
    lv_obj_set_style_text_color(s_alert_count_label, lv_color_hex(COLOR_WARNING), 0);

    s_alert_table = lv_table_create(card);
    lv_obj_set_size(s_alert_table, LCD_WIDTH - 16, CONTENT_H - 36);
    lv_obj_align(s_alert_table, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_table_set_col_cnt(s_alert_table, 3);
    lv_table_set_col_width(s_alert_table, 0, 60);
    lv_table_set_col_width(s_alert_table, 1, 160);
    lv_table_set_col_width(s_alert_table, 2, 50);
    lv_table_set_cell_value(s_alert_table, 0, 0, "Level");
    lv_table_set_cell_value(s_alert_table, 0, 1, "Message");
    lv_table_set_cell_value(s_alert_table, 0, 2, "State");
    lv_obj_set_style_text_font(s_alert_table, &lv_font_montserrat_14, 0);
    lv_obj_set_style_bg_color(s_alert_table, lv_color_hex(COLOR_CARD_ALT), 0);
    lv_obj_set_style_border_color(s_alert_table, lv_color_hex(COLOR_BORDER), 0);
    lv_obj_set_style_bg_color(s_alert_table, lv_color_hex(COLOR_CARD), LV_PART_ITEMS);
    lv_obj_set_style_text_color(s_alert_table, lv_color_hex(COLOR_TEXT), LV_PART_ITEMS);
    lv_obj_set_style_border_color(s_alert_table, lv_color_hex(COLOR_BORDER), LV_PART_ITEMS);
    lv_obj_set_style_pad_ver(s_alert_table, 2, LV_PART_ITEMS);
    lv_obj_set_style_pad_hor(s_alert_table, 4, LV_PART_ITEMS);

    add_demo_alerts();
}

static void create_settings_page(lv_obj_t *parent)
{
    lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_gap(parent, 3, 0);
    lv_obj_set_style_pad_all(parent, 2, 0);

    const app_config_t *cfg = config_get();
    char buf[16];

    lv_obj_t *card = make_card(parent, 138);
    lv_obj_t *lbl = make_label(card, "-- UART --", false);
    lv_obj_align(lbl, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t *row = make_row(card, 18, 20);
    lbl = make_label(row, "Baud", true);
    s_dd_baud = lv_dropdown_create(row);
    lv_dropdown_set_options(s_dd_baud, s_baud_options);
    lv_obj_set_width(s_dd_baud, 100);
    for (int i = 0; i < 8; i++) {
        if (s_baud_values[i] == cfg->uart.baudrate) {
            lv_dropdown_set_selected(s_dd_baud, i);
            break;
        }
    }

    row = make_row(card, 40, 20);
    lbl = make_label(row, "Data/Stop", true);
    s_dd_databits = lv_dropdown_create(row);
    lv_dropdown_set_options(s_dd_databits, s_databits_options);
    lv_obj_set_width(s_dd_databits, 40);
    lv_dropdown_set_selected(s_dd_databits, cfg->uart.data_bits - 7);
    s_dd_stopbits = lv_dropdown_create(row);
    lv_dropdown_set_options(s_dd_stopbits, s_stopbits_options);
    lv_obj_set_width(s_dd_stopbits, 40);
    lv_dropdown_set_selected(s_dd_stopbits, cfg->uart.stop_bits - 1);

    row = make_row(card, 62, 20);
    lbl = make_label(row, "Parity", true);
    s_dd_parity = lv_dropdown_create(row);
    lv_dropdown_set_options(s_dd_parity, s_parity_options);
    lv_obj_set_width(s_dd_parity, 80);
    lv_dropdown_set_selected(s_dd_parity, cfg->uart.parity);

    row = make_row(card, 84, 14);
    lbl = make_label(row, "FlowCtrl", true);
    s_sw_flowctl = lv_switch_create(row);
    lv_obj_set_size(s_sw_flowctl, 40, 16);
    if (cfg->uart.flow_control) lv_obj_add_state(s_sw_flowctl, LV_STATE_CHECKED);

    row = make_row(card, 100, 20);
    lbl = make_label(row, "Interface", true);
    s_dd_interface = lv_dropdown_create(row);
    lv_dropdown_set_options(s_dd_interface, "RS232\nRS485\nTTL");
    lv_obj_set_width(s_dd_interface, 80);
    lv_dropdown_set_selected(s_dd_interface, cfg->uart.interface_type);

    row = make_row(card, 122, 14);
    lbl = make_label(row, "DE Pin", true);
    s_ta_depin = lv_textarea_create(row);
    lv_obj_set_width(s_ta_depin, 40);
    lv_textarea_set_one_line(s_ta_depin, true);
    snprintf(buf, sizeof(buf), "%u", (unsigned)cfg->uart.de_pin);
    lv_textarea_set_text(s_ta_depin, buf);

    card = make_card(parent, 56);
    lbl = make_label(card, "-- Network --", false);
    lv_obj_align(lbl, LV_ALIGN_TOP_LEFT, 0, 0);

    row = make_row(card, 18, 20);
    lbl = make_label(row, "IP", true);
    s_ta_ip = lv_textarea_create(row);
    lv_obj_set_width(s_ta_ip, 120);
    lv_textarea_set_one_line(s_ta_ip, true);
    lv_textarea_set_text(s_ta_ip, cfg->network.ip);

    row = make_row(card, 40, 14);
    lbl = make_label(row, "Port", true);
    s_ta_port = lv_textarea_create(row);
    lv_obj_set_width(s_ta_port, 60);
    lv_textarea_set_one_line(s_ta_port, true);
    snprintf(buf, sizeof(buf), "%u", (unsigned)cfg->network.port);
    lv_textarea_set_text(s_ta_port, buf);

    card = make_card(parent, 130);
    lbl = make_label(card, "-- BLE --", false);
    lv_obj_align(lbl, LV_ALIGN_TOP_LEFT, 0, 0);

    row = make_row(card, 18, 14);
    lbl = make_label(row, "Name", true);
    s_ta_devname = lv_textarea_create(row);
    lv_obj_set_width(s_ta_devname, 120);
    lv_textarea_set_one_line(s_ta_devname, true);
    lv_textarea_set_text(s_ta_devname, cfg->ble.device_name);

    row = make_row(card, 34, 20);
    lbl = make_label(row, "Mode", true);
    s_dd_ble_mode = lv_dropdown_create(row);
    lv_dropdown_set_options(s_dd_ble_mode, "Slave\nMaster");
    lv_obj_set_width(s_dd_ble_mode, 80);
    lv_dropdown_set_selected(s_dd_ble_mode, cfg->ble.mode);

    row = make_row(card, 56, 14);
    lbl = make_label(row, "SvcUUID", true);
    s_ta_svc_uuid = lv_textarea_create(row);
    lv_obj_set_width(s_ta_svc_uuid, 160);
    lv_textarea_set_one_line(s_ta_svc_uuid, true);
    lv_textarea_set_text(s_ta_svc_uuid, cfg->ble.service_uuid);

    row = make_row(card, 72, 14);
    lbl = make_label(row, "TX UUID", true);
    s_ta_tx_uuid = lv_textarea_create(row);
    lv_obj_set_width(s_ta_tx_uuid, 160);
    lv_textarea_set_one_line(s_ta_tx_uuid, true);
    lv_textarea_set_text(s_ta_tx_uuid, cfg->ble.tx_uuid);

    row = make_row(card, 88, 14);
    lbl = make_label(row, "RX UUID", true);
    s_ta_rx_uuid = lv_textarea_create(row);
    lv_obj_set_width(s_ta_rx_uuid, 160);
    lv_textarea_set_one_line(s_ta_rx_uuid, true);
    lv_textarea_set_text(s_ta_rx_uuid, cfg->ble.rx_uuid);

    row = make_row(card, 104, 14);
    lbl = make_label(row, "MTU", true);
    s_ta_mtu = lv_textarea_create(row);
    lv_obj_set_width(s_ta_mtu, 40);
    lv_textarea_set_one_line(s_ta_mtu, true);
    snprintf(buf, sizeof(buf), "%u", (unsigned)cfg->ble.mtu_size);
    lv_textarea_set_text(s_ta_mtu, buf);

    row = make_row(card, 120, 14);
    lbl = make_label(row, "AdvInt", true);
    s_ta_adv_int = lv_textarea_create(row);
    lv_obj_set_width(s_ta_adv_int, 40);
    lv_textarea_set_one_line(s_ta_adv_int, true);
    snprintf(buf, sizeof(buf), "%u", (unsigned)cfg->ble.adv_interval);
    lv_textarea_set_text(s_ta_adv_int, buf);

    card = make_card(parent, 160);
    lbl = make_label(card, "-- WiFi --", false);
    lv_obj_align(lbl, LV_ALIGN_TOP_LEFT, 0, 0);

    row = make_row(card, 18, 20);
    lbl = make_label(row, "Mode", true);
    s_dd_wifi_mode = lv_dropdown_create(row);
    lv_dropdown_set_options(s_dd_wifi_mode, "STA\nAP\nSTA+AP");
    lv_obj_set_width(s_dd_wifi_mode, 60);
    lv_dropdown_set_selected(s_dd_wifi_mode, cfg->wifi.mode);

    row = make_row(card, 40, 20);
    lbl = make_label(row, "Band", true);
    s_dd_wifi_band = lv_dropdown_create(row);
    lv_dropdown_set_options(s_dd_wifi_band, "2.4GHz\n5GHz\nBoth");
    lv_obj_set_width(s_dd_wifi_band, 60);
    lv_dropdown_set_selected(s_dd_wifi_band, cfg->wifi.band);

    row = make_row(card, 62, 14);
    lbl = make_label(row, "SSID", true);
    s_ta_wifi_ssid = lv_textarea_create(row);
    lv_obj_set_width(s_ta_wifi_ssid, 120);
    lv_textarea_set_one_line(s_ta_wifi_ssid, true);
    lv_textarea_set_text(s_ta_wifi_ssid, cfg->wifi.ssid);

    row = make_row(card, 78, 14);
    lbl = make_label(row, "Pass", true);
    s_ta_wifi_pass = lv_textarea_create(row);
    lv_obj_set_width(s_ta_wifi_pass, 120);
    lv_textarea_set_one_line(s_ta_wifi_pass, true);
    lv_textarea_set_text(s_ta_wifi_pass, cfg->wifi.password);

    row = make_row(card, 94, 14);
    lbl = make_label(row, "AP Name", true);
    s_ta_ap_ssid = lv_textarea_create(row);
    lv_obj_set_width(s_ta_ap_ssid, 120);
    lv_textarea_set_one_line(s_ta_ap_ssid, true);
    lv_textarea_set_text(s_ta_ap_ssid, cfg->wifi.ap_ssid);

    row = make_row(card, 110, 14);
    lbl = make_label(row, "AP Pass", true);
    s_ta_ap_pass = lv_textarea_create(row);
    lv_obj_set_width(s_ta_ap_pass, 120);
    lv_textarea_set_one_line(s_ta_ap_pass, true);
    lv_textarea_set_text(s_ta_ap_pass, cfg->wifi.ap_password);

    row = make_row(card, 126, 20);
    lbl = make_label(row, "Proto", true);
    s_dd_wifi_proto = lv_dropdown_create(row);
    lv_dropdown_set_options(s_dd_wifi_proto, "HTTP\nMQTT\nTCP\nUDP");
    lv_obj_set_width(s_dd_wifi_proto, 60);
    lv_dropdown_set_selected(s_dd_wifi_proto, cfg->wifi.default_protocol);

    row = make_row(card, 148, 14);
    lbl = make_label(row, "Ch/Max", true);
    s_ta_ap_channel = lv_textarea_create(row);
    lv_obj_set_width(s_ta_ap_channel, 30);
    lv_textarea_set_one_line(s_ta_ap_channel, true);
    snprintf(buf, sizeof(buf), "%u", (unsigned)cfg->wifi.ap_channel);
    lv_textarea_set_text(s_ta_ap_channel, buf);
    s_ta_ap_maxconn = lv_textarea_create(row);
    lv_obj_set_width(s_ta_ap_maxconn, 30);
    lv_textarea_set_one_line(s_ta_ap_maxconn, true);
    snprintf(buf, sizeof(buf), "%u", (unsigned)cfg->wifi.ap_max_conn);
    lv_textarea_set_text(s_ta_ap_maxconn, buf);

    card = make_card(parent, 78);
    lbl = make_label(card, "-- Limits --", false);
    lv_obj_align(lbl, LV_ALIGN_TOP_LEFT, 0, 0);

    row = make_row(card, 18, 14);
    lbl = make_label(row, "AlertHist", true);
    s_ta_maxhist = lv_textarea_create(row);
    lv_obj_set_width(s_ta_maxhist, 50);
    lv_textarea_set_one_line(s_ta_maxhist, true);
    snprintf(buf, sizeof(buf), "%" PRIu32 "", cfg->alert.max_history);
    lv_textarea_set_text(s_ta_maxhist, buf);

    row = make_row(card, 34, 14);
    lbl = make_label(row, "AlertHdl", true);
    s_ta_maxhandler = lv_textarea_create(row);
    lv_obj_set_width(s_ta_maxhandler, 50);
    lv_textarea_set_one_line(s_ta_maxhandler, true);
    snprintf(buf, sizeof(buf), "%" PRIu32 "", cfg->alert.max_handlers);
    lv_textarea_set_text(s_ta_maxhandler, buf);

    row = make_row(card, 50, 14);
    lbl = make_label(row, "MaxDev", true);
    s_ta_maxdev = lv_textarea_create(row);
    lv_obj_set_width(s_ta_maxdev, 50);
    lv_textarea_set_one_line(s_ta_maxdev, true);
    snprintf(buf, sizeof(buf), "%" PRIu32 "", cfg->device.max_count);
    lv_textarea_set_text(s_ta_maxdev, buf);

    row = make_row(card, 66, 14);
    lbl = make_label(row, "MaxFrame", true);
    s_ta_maxframe = lv_textarea_create(row);
    lv_obj_set_width(s_ta_maxframe, 50);
    lv_textarea_set_one_line(s_ta_maxframe, true);
    snprintf(buf, sizeof(buf), "%" PRIu32 "", cfg->protocol.max_frame_size);
    lv_textarea_set_text(s_ta_maxframe, buf);

    card = make_card(parent, 78);
    lbl = make_label(card, "-- Display --", false);
    lv_obj_align(lbl, LV_ALIGN_TOP_LEFT, 0, 0);

    row = make_row(card, 18, 14);
    lbl = make_label(row, "Width", true);
    s_ta_width = lv_textarea_create(row);
    lv_obj_set_width(s_ta_width, 50);
    lv_textarea_set_one_line(s_ta_width, true);
    snprintf(buf, sizeof(buf), "%u", (unsigned)cfg->display.screen_width);
    lv_textarea_set_text(s_ta_width, buf);

    row = make_row(card, 34, 14);
    lbl = make_label(row, "Height", true);
    s_ta_height = lv_textarea_create(row);
    lv_obj_set_width(s_ta_height, 50);
    lv_textarea_set_one_line(s_ta_height, true);
    snprintf(buf, sizeof(buf), "%u", (unsigned)cfg->display.screen_height);
    lv_textarea_set_text(s_ta_height, buf);

    row = make_row(card, 50, 20);
    lbl = make_label(row, "Depth", true);
    s_dd_depth = lv_dropdown_create(row);
    lv_dropdown_set_options(s_dd_depth, "8-bit\n16-bit\n24-bit\n32-bit");
    lv_obj_set_width(s_dd_depth, 60);
    lv_dropdown_set_selected(s_dd_depth, cfg->display.color_depth == 8 ? 0 :
                             cfg->display.color_depth == 16 ? 1 :
                             cfg->display.color_depth == 24 ? 2 : 3);

    row = make_row(card, 72, 20);
    lbl = make_label(row, "Theme", true);
    s_dd_theme = lv_dropdown_create(row);
    lv_dropdown_set_options(s_dd_theme, "Dark\nLight");
    lv_obj_set_width(s_dd_theme, 60);
    lv_dropdown_set_selected(s_dd_theme, cfg->display.theme);

    card = make_card(parent, 130);
    lbl = make_label(card, "-- Log --", false);
    lv_obj_align(lbl, LV_ALIGN_TOP_LEFT, 0, 0);

    row = make_row(card, 18, 20);
    lbl = make_label(row, "Level", true);
    s_dd_log_level = lv_dropdown_create(row);
    lv_dropdown_set_options(s_dd_log_level, "None\nFatal\nError\nWarn\nInfo\nDebug");
    lv_obj_set_width(s_dd_log_level, 60);
    lv_dropdown_set_selected(s_dd_log_level, cfg->log.level);

    row = make_row(card, 40, 14);
    lbl = make_label(row, "Console", true);
    s_sw_log_console = lv_switch_create(row);
    lv_obj_set_size(s_sw_log_console, 40, 16);
    if (cfg->log.targets & 0x01) lv_obj_add_state(s_sw_log_console, LV_STATE_CHECKED);

    row = make_row(card, 56, 14);
    lbl = make_label(row, "File", true);
    s_sw_log_file = lv_switch_create(row);
    lv_obj_set_size(s_sw_log_file, 40, 16);
    if (cfg->log.targets & 0x02) lv_obj_add_state(s_sw_log_file, LV_STATE_CHECKED);

    row = make_row(card, 72, 14);
    lbl = make_label(row, "UART", true);
    s_sw_log_uart = lv_switch_create(row);
    lv_obj_set_size(s_sw_log_uart, 40, 16);
    if (cfg->log.targets & 0x04) lv_obj_add_state(s_sw_log_uart, LV_STATE_CHECKED);

    row = make_row(card, 88, 14);
    lbl = make_label(row, "File", true);
    s_ta_log_filepath = lv_textarea_create(row);
    lv_obj_set_width(s_ta_log_filepath, 100);
    lv_textarea_set_one_line(s_ta_log_filepath, true);
    lv_textarea_set_text(s_ta_log_filepath, cfg->log.file_path);

    row = make_row(card, 104, 14);
    lbl = make_label(row, "MaxKB", true);
    s_ta_log_maxsize = lv_textarea_create(row);
    lv_obj_set_width(s_ta_log_maxsize, 50);
    lv_textarea_set_one_line(s_ta_log_maxsize, true);
    snprintf(buf, sizeof(buf), "%u", (unsigned)(cfg->log.file_max_size / 1024));
    lv_textarea_set_text(s_ta_log_maxsize, buf);

    row = make_row(card, 120, 14);
    lbl = make_label(row, "Ts/Mod", true);
    s_sw_log_timestamp = lv_switch_create(row);
    lv_obj_set_size(s_sw_log_timestamp, 40, 16);
    if (cfg->log.show_timestamp) lv_obj_add_state(s_sw_log_timestamp, LV_STATE_CHECKED);
    s_sw_log_module = lv_switch_create(row);
    lv_obj_set_size(s_sw_log_module, 40, 16);
    if (cfg->log.show_module) lv_obj_add_state(s_sw_log_module, LV_STATE_CHECKED);

    card = make_card(parent, 30);
    row = make_row(card, 4, 22);

    lv_obj_t *btn_save = lv_btn_create(row);
    lv_obj_set_size(btn_save, 70, 22);
    lv_obj_set_style_bg_color(btn_save, lv_color_hex(COLOR_SUCCESS), 0);
    lv_obj_set_style_bg_opa(btn_save, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(btn_save, 4, 0);
    lbl = make_label(btn_save, "Save", false);
    lv_obj_set_style_text_color(lbl, lv_color_hex(0xffffff), 0);
    lv_obj_center(lbl);

    static lv_obj_t *save_msg = NULL;
    save_msg = make_label(row, "", false);
    lv_obj_set_width(save_msg, 80);
    lv_obj_add_event_cb(btn_save, on_apply_click, LV_EVENT_CLICKED, save_msg);

    lv_obj_t *btn_reset = lv_btn_create(row);
    lv_obj_set_size(btn_reset, 70, 22);
    lv_obj_set_style_bg_color(btn_reset, lv_color_hex(COLOR_WARNING), 0);
    lv_obj_set_style_bg_opa(btn_reset, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(btn_reset, 4, 0);
    lbl = make_label(btn_reset, "Reset", false);
    lv_obj_set_style_text_color(lbl, lv_color_hex(0xffffff), 0);
    lv_obj_center(lbl);
    lv_obj_add_event_cb(btn_reset, on_reset_click, LV_EVENT_CLICKED, save_msg);
}

static void ui_lvgl_update_cb(lv_timer_t *timer)
{
    (void)timer;
    s_uptime_counter++;
    s_progress_val = (s_progress_val + 1) % 101;

    if (s_current_page == UI_PAGE_HOME) {
        ui_page_home_update();
    }
}

result_t ui_lvgl_init(void)
{
    LOG_INFO(TAG, "Initializing LVGL...");

    lv_init();
    lv_tick_init();

    ui_display_init();

    s_display = lv_display_create(LCD_WIDTH, LCD_HEIGHT);
    lv_display_set_buffers(s_display, s_buf1, s_buf2,
                           sizeof(s_buf1), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(s_display, ui_lvgl_flush_cb);

    ui_input_init();
    s_indev = lv_indev_create();
    lv_indev_set_type(s_indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(s_indev, ui_lvgl_indev_cb);

    lv_style_init(&s_style_btn_normal);
    lv_style_set_bg_color(&s_style_btn_normal, lv_color_hex(COLOR_CARD));
    lv_style_set_bg_opa(&s_style_btn_normal, LV_OPA_COVER);
    lv_style_set_radius(&s_style_btn_normal, 4);
    lv_style_set_pad_all(&s_style_btn_normal, 0);

    lv_style_init(&s_style_btn_active);
    lv_style_set_bg_color(&s_style_btn_active, lv_color_hex(COLOR_ACCENT));
    lv_style_set_bg_opa(&s_style_btn_active, LV_OPA_COVER);
    lv_style_set_radius(&s_style_btn_active, 4);
    lv_style_set_pad_all(&s_style_btn_active, 0);

    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, lv_color_hex(COLOR_BG), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    create_header(scr);

    lv_obj_t *content = lv_obj_create(scr);
    lv_obj_remove_style_all(content);
    lv_obj_set_size(content, LCD_WIDTH, CONTENT_H);
    lv_obj_align(content, LV_ALIGN_TOP_MID, 0, HEADER_H);
    lv_obj_clear_flag(content, LV_OBJ_FLAG_SCROLLABLE);

    for (int i = 0; i < UI_PAGE_MAX; i++) {
        s_pages[i] = lv_obj_create(content);
        lv_obj_remove_style_all(s_pages[i]);
        lv_obj_set_size(s_pages[i], LCD_WIDTH, CONTENT_H);
        lv_obj_align(s_pages[i], LV_ALIGN_TOP_MID, 0, 0);
        lv_obj_add_flag(s_pages[i], LV_OBJ_FLAG_HIDDEN);
    }

    lv_obj_set_flex_flow(s_pages[UI_PAGE_SETTINGS], LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_gap(s_pages[UI_PAGE_SETTINGS], 3, 0);
    lv_obj_set_style_pad_all(s_pages[UI_PAGE_SETTINGS], 2, 0);
    lv_obj_set_scroll_dir(s_pages[UI_PAGE_SETTINGS], LV_DIR_VER);
    lv_obj_set_scrollbar_mode(s_pages[UI_PAGE_SETTINGS], LV_SCROLLBAR_MODE_AUTO);

    create_home_page(s_pages[UI_PAGE_HOME]);
    create_device_page(s_pages[UI_PAGE_DEVICE]);
    create_alert_page(s_pages[UI_PAGE_ALERT]);
    create_settings_page(s_pages[UI_PAGE_SETTINGS]);

    create_nav(scr);

    s_update_timer = lv_timer_create(ui_lvgl_update_cb, 1000, NULL);

    LOG_INFO(TAG, "LVGL initialized successfully");
    return RESULT_OK;
}

result_t ui_lvgl_update(void)
{
#ifdef PLATFORM_WINDOWS
    extern void ui_windows_process_messages(void);
    ui_windows_process_messages();
#endif
    lv_timer_handler();
    return RESULT_OK;
}

result_t ui_lvgl_set_status(const char *text)
{
    if (!text) return RESULT_INVALID_PARAM;

    lv_obj_t *scr = lv_scr_act();
    lv_obj_t *toast = lv_label_create(scr);
    lv_label_set_text(toast, text);
    lv_obj_set_style_bg_color(toast, lv_color_hex(COLOR_CARD), 0);
    lv_obj_set_style_bg_opa(toast, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(toast, lv_color_hex(COLOR_TEXT), 0);
    lv_obj_set_style_text_font(toast, &lv_font_montserrat_14, 0);
    lv_obj_set_style_radius(toast, 6, 0);
    lv_obj_set_style_pad_all(toast, 6, 0);
    lv_obj_align(toast, LV_ALIGN_BOTTOM_MID, 0, -50);
    lv_obj_set_style_bg_color(toast, lv_color_hex(COLOR_SUCCESS), 0);

    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, toast);
    lv_anim_set_time(&a, 2000);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_style_opa);
    lv_anim_set_values(&a, LV_OPA_COVER, LV_OPA_TRANSP);
    lv_anim_set_path_cb(&a, lv_anim_path_linear);
    lv_anim_set_ready_cb(&a, (lv_anim_ready_cb_t)lv_obj_del);
    lv_anim_start(&a);

    return RESULT_OK;
}

result_t ui_lvgl_set_progress(uint8_t percent)
{
    if (s_home_progress) {
        lv_bar_set_value(s_home_progress, percent, LV_ANIM_ON);
    }
    return RESULT_OK;
}

bool ui_lvgl_is_running(void)
{
    return s_ui_running;
}

bool ui_display_is_running(void)
{
    return s_ui_running;
}

void ui_lvgl_deinit(void)
{
    s_ui_running = false;
    ui_display_deinit();
    ui_input_deinit();
    lv_deinit();
    LOG_INFO(TAG, "LVGL deinitialized");
}

result_t ui_page_home_init(void *parent) { (void)parent; return RESULT_OK; }
result_t ui_page_device_init(void *parent) { (void)parent; return RESULT_OK; }
result_t ui_page_alert_init(void *parent) { (void)parent; return RESULT_OK; }
result_t ui_page_settings_init(void *parent) { (void)parent; return RESULT_OK; }

result_t ui_page_home_update(void)
{
    if (!s_home_uptime) return RESULT_OK;

    uint32_t sec = s_uptime_counter;
    uint32_t h = sec / 3600;
    uint32_t m = (sec % 3600) / 60;
    uint32_t s = sec % 60;
    char buf[32];
    if (h > 0)
        snprintf(buf, sizeof(buf), "%" PRIu32 "h %" PRIu32 "m %" PRIu32 "s", h, m, s);
    else if (m > 0)
        snprintf(buf, sizeof(buf), "%" PRIu32 "m %" PRIu32 "s", m, s);
    else
        snprintf(buf, sizeof(buf), "%" PRIu32 "s", s);
    lv_label_set_text(s_home_uptime, buf);

    uint8_t pval = s_progress_val > 100 ? 100 : s_progress_val;
    lv_bar_set_value(s_home_progress, pval, LV_ANIM_ON);
    snprintf(buf, sizeof(buf), "%u%%", pval);
    lv_label_set_text(s_home_progress_label, buf);

    return RESULT_OK;
}

result_t ui_page_device_update(void)
{
    if (!s_device_table || !s_device_count_label) return RESULT_OK;

    char buf[16];
    snprintf(buf, sizeof(buf), "%" PRIu32 "", s_device_count);
    lv_label_set_text(s_device_count_label, buf);

    lv_table_set_row_cnt(s_device_table, s_device_count + 1);

    for (uint32_t i = 0; i < s_device_count && i < MAX_DEVICES; i++) {
        lv_table_set_cell_value(s_device_table, i + 1, 0, s_devices[i].name);
        if (s_devices[i].state < 5)
            lv_table_set_cell_value(s_device_table, i + 1, 1, s_state_names[s_devices[i].state]);
        else
            lv_table_set_cell_value(s_device_table, i + 1, 1, "?");
        snprintf(buf, sizeof(buf), "%" PRIu32 "", s_devices[i].error_count);
        lv_table_set_cell_value(s_device_table, i + 1, 2, buf);
    }

    return RESULT_OK;
}

result_t ui_page_alert_update(void)
{
    if (!s_alert_table || !s_alert_count_label) return RESULT_OK;

    char buf[32];
    snprintf(buf, sizeof(buf), "%" PRIu32 " active", s_active_alert_count);
    lv_label_set_text(s_alert_count_label, buf);

    lv_table_set_row_cnt(s_alert_table, s_alert_count + 1);

    for (uint32_t i = 0; i < s_alert_count && i < MAX_ALERTS; i++) {
        if (s_alerts[i].level < 4)
            lv_table_set_cell_value(s_alert_table, i + 1, 0, s_level_names[s_alerts[i].level]);
        else
            lv_table_set_cell_value(s_alert_table, i + 1, 0, "?");
        lv_table_set_cell_value(s_alert_table, i + 1, 1, s_alerts[i].message);
        const char *st = (s_alerts[i].state == 0) ? "Active" :
                         (s_alerts[i].state == 1) ? "Acked" : "Cleared";
        lv_table_set_cell_value(s_alert_table, i + 1, 2, st);
    }

    return RESULT_OK;
}

#endif
#endif
