#include "app/app.h"
#include "core/event_bus.h"
#include "core/module.h"
#include "core/log.h"
#include "hal/hal.h"

#if MODULE_ALERT
#include "alert/alert.h"
#endif
#if MODULE_STORAGE
#include "storage/storage_kv.h"
#include "storage/storage_flash.h"
#endif
#if MODULE_PROTOCOL
#include "protocol/protocol.h"
#include "protocols/custom_binary/custom_binary.h"
#include "protocols/modbus_rtu/modbus_rtu.h"
#include "protocols/modbus_tcp/modbus_tcp.h"
#include "protocols/http/protocol_http.h"
#include "protocols/tcp/protocol_tcp.h"
#include "protocols/udp/protocol_udp.h"
#include "protocols/mqtt/protocol_mqtt.h"
#endif
#if MODULE_DEVICE
#include "device/device.h"
#endif
#if MODULE_UI_LVGL
#include "ui/ui.h"
#endif

#define TAG "MAIN"

static event_bus_t g_event_bus;
#if MODULE_STORAGE
static storage_handle_t s_flash_storage;
#endif

#if MODULE_ALERT
static void on_alert_handler(const alert_record_t *record, void *user_data)
{
    (void)user_data;
    LOG_INFO(TAG, "Alert callback: id=%u type=%d level=%d msg=%s",
             record->id, record->type, record->level, record->message);
}
#endif

result_t app_init(void)
{
    LOG_INFO(TAG, "Initializing embedded platform...");

    hal_init_all();

    event_bus_init(&g_event_bus);

#if MODULE_ALERT
    alert_init(&g_event_bus);
    alert_handler_reg_t alert_reg = {
        .on_alert = on_alert_handler,
        .user_data = NULL,
    };
    alert_register_handler(&alert_reg);
#endif

#if MODULE_STORAGE
    storage_flash_create(&s_flash_storage);
    storage_kv_init(&s_flash_storage);
#endif

#if MODULE_PROTOCOL
    protocol_init(&g_event_bus);
    protocol_register(&custom_binary_def);
    protocol_register(&modbus_rtu_def);
    protocol_register(&modbus_tcp_def);
    protocol_register(&protocol_http_def);
    protocol_register(&protocol_tcp_def);
    protocol_register(&protocol_udp_def);
    protocol_register(&protocol_mqtt_def);
#endif

#if MODULE_DEVICE
    device_init(&g_event_bus);
#endif

#if MODULE_UI_LVGL
    ui_init(&g_event_bus);
    ui_start();
#endif

    LOG_INFO(TAG, "System initialized successfully");
    return RESULT_OK;
}

void app_run(void)
{
    LOG_INFO(TAG, "Starting main loop...");

    event_t startup_evt = {
        .type = EVT_SYSTEM_STARTUP,
        .timestamp = hal_get_tick_ms(),
    };
    event_bus_publish(&g_event_bus, &startup_evt);

    while (1) {
        event_bus_process(&g_event_bus);
#if MODULE_UI_LVGL
        ui_update();
        if (!ui_display_is_running()) break;
#endif
        hal_delay_ms(1);
    }
}

int main(void)
{
    result_t ret = app_init();
    if (ret != RESULT_OK) {
        LOG_ERROR(TAG, "Initialization failed: %d", ret);
        return 1;
    }
    app_run();
    return 0;
}
