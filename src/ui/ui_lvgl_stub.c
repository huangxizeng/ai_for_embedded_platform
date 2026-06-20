/**
 * LVGL Stub - used when LVGL source is not available
 */

#include "ui/ui.h"
#include "ui/ui_display.h"
#include "ui/ui_input.h"
#include "core/log.h"

#define TAG "UI_LVGL"

result_t ui_lvgl_init(void)
{
    ui_display_init();
    ui_input_init();
    LOG_INFO(TAG, "UI initialized (LVGL stub mode)");
    return RESULT_OK;
}

result_t ui_lvgl_update(void)
{
    return RESULT_OK;
}

result_t ui_lvgl_set_status(const char *text)
{
    (void)text;
    return RESULT_OK;
}

result_t ui_lvgl_set_progress(uint8_t percent)
{
    (void)percent;
    return RESULT_OK;
}

void ui_lvgl_deinit(void)
{
    ui_display_deinit();
    ui_input_deinit();
    LOG_INFO(TAG, "UI deinitialized (stub mode)");
}

bool ui_display_is_running(void)
{
    return true;
}
