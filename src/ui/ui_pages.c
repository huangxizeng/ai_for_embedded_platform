#include "ui/ui_pages.h"
#include "ui/ui.h"
#include "core/log.h"
#include <string.h>

#define TAG "UI_PAGES"

result_t ui_page_home_init(void *parent)
{
    (void)parent;
    LOG_INFO(TAG, "Home page initialized");
    return RESULT_OK;
}

result_t ui_page_device_init(void *parent)
{
    (void)parent;
    LOG_INFO(TAG, "Device page initialized");
    return RESULT_OK;
}

result_t ui_page_alert_init(void *parent)
{
    (void)parent;
    LOG_INFO(TAG, "Alert page initialized");
    return RESULT_OK;
}

result_t ui_page_settings_init(void *parent)
{
    (void)parent;
    LOG_INFO(TAG, "Settings page initialized");
    return RESULT_OK;
}

result_t ui_page_home_update(void)
{
    return RESULT_OK;
}

result_t ui_page_device_update(void)
{
    LOG_DEBUG(TAG, "Device page updated");
    return RESULT_OK;
}

result_t ui_page_alert_update(void)
{
    return RESULT_OK;
}
