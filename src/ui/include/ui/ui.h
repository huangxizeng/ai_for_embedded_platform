#ifndef UI_H
#define UI_H

#include "core/types.h"
#include "core/event_bus.h"

typedef struct {
    uint16_t screen_width;
    uint16_t screen_height;
    uint8_t  color_depth;
    void    *display_buf1;
    void    *display_buf2;
    size_t   buf_size;
} ui_config_t;

typedef enum {
    UI_PAGE_HOME = 0,
    UI_PAGE_DEVICE,
    UI_PAGE_ALERT,
    UI_PAGE_SETTINGS,
    UI_PAGE_MAX,
} ui_page_t;

typedef void (*ui_event_cb)(ui_page_t page, const char *action, void *user_data);

result_t ui_init(event_bus_t *bus);
result_t ui_configure(const ui_config_t *config);
result_t ui_start(void);
result_t ui_stop(void);
result_t ui_update(void);
result_t ui_navigate(ui_page_t page);
result_t ui_set_event_callback(ui_event_cb cb, void *user_data);

result_t ui_show_alert(uint32_t alert_id, const char *message, uint8_t level);
result_t ui_show_device_status(uint32_t device_id, const char *name, uint8_t state);
result_t ui_show_toast(const char *message, uint32_t duration_ms);

void     ui_deinit(void);

#endif
