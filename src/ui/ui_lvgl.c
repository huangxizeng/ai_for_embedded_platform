/**
 * LVGL Integration Layer (LVGL v9 API)
 */

#ifdef LVGL_ENABLED
#if LVGL_ENABLED

#include "ui/ui.h"
#include "ui/ui_display.h"
#include "ui/ui_input.h"
#include "core/log.h"
#include "core/event_bus.h"

#define TAG "UI_LVGL"

#include "lvgl.h"
#include "lvgl_tick.h"

static lv_display_t *s_display;
static lv_indev_t   *s_indev;

static lv_color_t s_buf1[LCD_WIDTH * LCD_HEIGHT / 10];
static lv_color_t s_buf2[LCD_WIDTH * LCD_HEIGHT / 10];

static lv_obj_t *s_scr_main;
static lv_obj_t *s_lbl_title;
static lv_obj_t *s_lbl_status;
static lv_obj_t *s_bar_progress;

static lv_timer_t *s_update_timer;

static void ui_lvgl_flush_cb(lv_display_t *disp, const lv_area_t *area,
                              uint8_t *color_p)
{
    (void)disp;
    ui_display_flush(area->x1, area->y1, area->x2, area->y2, color_p);
    lv_display_flush_ready(disp);
}

static void ui_lvgl_indev_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    int16_t x, y;
    bool pressed;
    ui_input_read(&x, &y, &pressed);
    if (pressed) {
        data->state = LV_INDEV_STATE_PRESSED;
        data->point.x = x;
        data->point.y = y;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

static void ui_lvgl_update_cb(lv_timer_t *timer)
{
    (void)timer;
}

result_t ui_lvgl_init(void)
{
    LOG_INFO(TAG, "Initializing LVGL...");

    lv_tick_init();
    lv_init();

    ui_display_init();

    s_display = lv_display_create(LCD_WIDTH, LCD_HEIGHT);
    lv_display_set_buffers(s_display, s_buf1, s_buf2,
                           sizeof(s_buf1), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(s_display, ui_lvgl_flush_cb);

    ui_input_init();
    s_indev = lv_indev_create();
    lv_indev_set_type(s_indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(s_indev, ui_lvgl_indev_cb);

    s_scr_main = lv_scr_act();
    lv_obj_set_style_bg_color(s_scr_main, lv_color_hex(0x1a1a2e), 0);

    s_lbl_title = lv_label_create(s_scr_main);
    lv_label_set_text(s_lbl_title, "Embedded Platform");
    lv_obj_set_style_text_color(s_lbl_title, lv_color_hex(0xe94560), 0);
    lv_obj_set_style_text_font(s_lbl_title, &lv_font_montserrat_20, 0);
    lv_obj_align(s_lbl_title, LV_ALIGN_TOP_MID, 0, 20);

    s_lbl_status = lv_label_create(s_scr_main);
    lv_label_set_text(s_lbl_status, "Status: Running");
    lv_obj_set_style_text_color(s_lbl_status, lv_color_hex(0x16c79a), 0);
    lv_obj_align(s_lbl_status, LV_ALIGN_CENTER, 0, 0);

    s_bar_progress = lv_bar_create(s_scr_main);
    lv_bar_set_range(s_bar_progress, 0, 100);
    lv_bar_set_value(s_bar_progress, 0, LV_ANIM_OFF);
    lv_obj_set_width(s_bar_progress, 200);
    lv_obj_align(s_bar_progress, LV_ALIGN_BOTTOM_MID, 0, -30);

    s_update_timer = lv_timer_create(ui_lvgl_update_cb, 100, NULL);

    LOG_INFO(TAG, "LVGL initialized successfully");
    return RESULT_OK;
}

result_t ui_lvgl_update(void)
{
    lv_timer_handler();
    return RESULT_OK;
}

result_t ui_lvgl_set_status(const char *text)
{
    if (s_lbl_status && text) {
        lv_label_set_text(s_lbl_status, text);
    }
    return RESULT_OK;
}

result_t ui_lvgl_set_progress(uint8_t percent)
{
    if (s_bar_progress) {
        lv_bar_set_value(s_bar_progress, percent, LV_ANIM_ON);
    }
    return RESULT_OK;
}

void ui_lvgl_deinit(void)
{
    ui_display_deinit();
    ui_input_deinit();
    lv_deinit();
    LOG_INFO(TAG, "LVGL deinitialized");
}

#endif
#endif
