#include "ui/ui_display.h"
#include "core/log.h"
#include <string.h>

#define TAG "UI_DISP"

static uint16_t s_framebuf[LCD_WIDTH * LCD_HEIGHT];

result_t ui_display_init(void)
{
    memset(s_framebuf, 0, sizeof(s_framebuf));
    LOG_INFO(TAG, "Display initialized: %dx%d", LCD_WIDTH, LCD_HEIGHT);
    return RESULT_OK;
}

result_t ui_display_flush(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2,
                          const uint8_t *color_p)
{
    (void)x1; (void)y1; (void)x2; (void)y2;
    (void)color_p;
    return RESULT_OK;
}

void ui_display_deinit(void)
{
    LOG_INFO(TAG, "Display deinitialized");
}
