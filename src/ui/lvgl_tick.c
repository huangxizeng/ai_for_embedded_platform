#include "lvgl_tick.h"
#include "hal/hal.h"

uint32_t lv_tick_custom_get_ms(void)
{
    return hal_get_tick_ms();
}
