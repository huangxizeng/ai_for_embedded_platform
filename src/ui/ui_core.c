#include "ui/ui.h"
#include "ui/ui_pages.h"
#include "core/log.h"
#include <string.h>

#define TAG "UI"

static event_bus_t *s_event_bus;
static ui_event_cb  s_event_callback;
static void        *s_event_user_data;
static ui_page_t    s_current_page;
static bool         s_running;

static void on_alert_event(const event_t *event, void *user_data)
{
    (void)user_data;
    if (event->type == EVT_ALERT_TRIGGERED) {
        uint32_t alert_id = event->source_id;
        ui_show_alert(alert_id, "Alert triggered", 1);
    }
}

static void on_device_event(const event_t *event, void *user_data)
{
    (void)user_data;
    if (event->type == EVT_DEVICE_STATE_CHANGED) {
        ui_page_device_update();
    }
}

result_t ui_init(event_bus_t *bus)
{
    if (!bus) return RESULT_INVALID_PARAM;
    s_event_bus = bus;
    s_current_page = UI_PAGE_HOME;
    s_running = false;
    s_event_callback = NULL;

    event_bus_subscribe(bus, EVT_ALERT_TRIGGERED, on_alert_event, NULL);
    event_bus_subscribe(bus, EVT_DEVICE_STATE_CHANGED, on_device_event, NULL);

    /* Initialize LVGL (real or stub) */
    ui_lvgl_init();

    LOG_INFO(TAG, "UI module initialized");
    return RESULT_OK;
}

result_t ui_configure(const ui_config_t *config)
{
    (void)config;
    LOG_INFO(TAG, "UI configured");
    return RESULT_OK;
}

result_t ui_start(void)
{
    s_running = true;
    ui_page_home_init(NULL);
    LOG_INFO(TAG, "UI started");
    return RESULT_OK;
}

result_t ui_stop(void)
{
    s_running = false;
    LOG_INFO(TAG, "UI stopped");
    return RESULT_OK;
}

result_t ui_update(void)
{
    if (!s_running) return RESULT_OK;

    if (!ui_display_is_running()) {
        s_running = false;
        return RESULT_OK;
    }

    ui_lvgl_update();

    switch (s_current_page) {
    case UI_PAGE_HOME:
        ui_page_home_update();
        break;
    case UI_PAGE_DEVICE:
        ui_page_device_update();
        break;
    case UI_PAGE_ALERT:
        ui_page_alert_update();
        break;
    default:
        break;
    }
    return RESULT_OK;
}

result_t ui_navigate(ui_page_t page)
{
    if (page >= UI_PAGE_MAX) return RESULT_INVALID_PARAM;
    s_current_page = page;
    LOG_INFO(TAG, "Navigated to page %d", page);
    return RESULT_OK;
}

result_t ui_set_event_callback(ui_event_cb cb, void *user_data)
{
    s_event_callback = cb;
    s_event_user_data = user_data;
    return RESULT_OK;
}

result_t ui_show_alert(uint32_t alert_id, const char *message, uint8_t level)
{
    LOG_INFO(TAG, "Alert: id=%u level=%d msg=%s", alert_id, level, message ? message : "");
    ui_lvgl_set_status(message ? message : "Alert");
    return RESULT_OK;
}

result_t ui_show_device_status(uint32_t device_id, const char *name, uint8_t state)
{
    LOG_INFO(TAG, "Device: id=%u name=%s state=%d", device_id, name ? name : "", state);
    return RESULT_OK;
}

result_t ui_show_toast(const char *message, uint32_t duration_ms)
{
    (void)duration_ms;
    LOG_INFO(TAG, "Toast: %s", message ? message : "");
    ui_lvgl_set_status(message ? message : "");
    return RESULT_OK;
}

void ui_deinit(void)
{
    s_running = false;
    ui_lvgl_deinit();
    s_event_bus = NULL;
    s_event_callback = NULL;
    LOG_INFO(TAG, "UI module deinitialized");
}
