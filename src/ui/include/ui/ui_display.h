#ifndef UI_DISPLAY_H
#define UI_DISPLAY_H

#include "core/types.h"

#define LCD_WIDTH    320
#define LCD_HEIGHT   240
#define LCD_BUF_SIZE (LCD_WIDTH * LCD_HEIGHT / 10)

result_t ui_display_init(void);
result_t ui_display_flush(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2,
                          const uint8_t *color_p);
void     ui_display_deinit(void);

#endif
