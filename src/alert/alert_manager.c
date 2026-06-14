#include "alert/alert.h"
#include "core/log.h"

#define TAG "ALERT_MGR"

void alert_manager_init(event_bus_t *bus)
{
    alert_init(bus);
    LOG_INFO(TAG, "Alert manager initialized");
}

void alert_manager_deinit(void)
{
    alert_deinit();
}
