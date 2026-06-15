#ifndef UI_INPUT_H
#define UI_INPUT_H

#include "core/types.h"

result_t ui_input_init(void);
result_t ui_input_read(int16_t *x, int16_t *y, bool *pressed);
void     ui_input_deinit(void);

#endif
