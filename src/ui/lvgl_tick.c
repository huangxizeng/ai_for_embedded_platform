#include "lvgl_tick.h"
#include "hal/hal.h"

#ifdef LVGL_ENABLED
#if LVGL_ENABLED
#include "lvgl.h"
#endif
#endif

uint32_t lv_tick_custom_get_ms(void)
{
    return hal_get_tick_ms();
}

void lv_tick_init(void)
{
#if LVGL_ENABLED
    lv_tick_set_cb(lv_tick_custom_get_ms);
#endif
}
