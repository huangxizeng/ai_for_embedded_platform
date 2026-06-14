#ifndef UI_PAGES_H
#define UI_PAGES_H

#include "core/types.h"

result_t ui_page_home_init(void *parent);
result_t ui_page_device_init(void *parent);
result_t ui_page_alert_init(void *parent);
result_t ui_page_settings_init(void *parent);

result_t ui_page_home_update(void);
result_t ui_page_device_update(void);
result_t ui_page_alert_update(void);

#endif
