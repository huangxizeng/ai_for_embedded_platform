#ifdef PLATFORM_WINDOWS

#include "ui/ui_input.h"
#include "core/log.h"

#define TAG "UI_INPUT"

extern void ui_windows_get_mouse(int16_t *x, int16_t *y, bool *pressed);

result_t ui_input_init(void)
{
    LOG_INFO(TAG, "Input initialized (Windows mouse)");
    return RESULT_OK;
}

result_t ui_input_read(int16_t *x, int16_t *y, bool *pressed)
{
    ui_windows_get_mouse(x, y, pressed);
    return RESULT_OK;
}

void ui_input_deinit(void)
{
}

#endif
