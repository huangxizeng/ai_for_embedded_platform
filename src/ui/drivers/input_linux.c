#include "ui/ui_input.h"
#include "core/log.h"

#define TAG "UI_INPUT"

result_t ui_input_init(void)
{
    LOG_INFO(TAG, "Input initialized (touch simulation)");
    return RESULT_OK;
}

result_t ui_input_read(int16_t *x, int16_t *y, bool *pressed)
{
    if (x) *x = 0;
    if (y) *y = 0;
    if (pressed) *pressed = false;
    return RESULT_OK;
}

void ui_input_deinit(void)
{
}
