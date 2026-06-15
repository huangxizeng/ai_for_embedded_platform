/**
 * LVGL Integration Layer
 * 
 * This file provides the bridge between LVGL and the embedded platform.
 * When LVGL is available (third_party/lvgl exists), this provides
 * full LVGL integration with display/input drivers.
 */

#ifdef LVGL_ENABLED
#if LVGL_ENABLED

#include "ui/ui.h"
#include "ui/ui_display.h"
#include "ui/ui_input.h"
#include "core/log.h"
#include "core/event_bus.h"

#define TAG "UI_LVGL"

/* LVGL headers */
#include "lvgl.h"

/* Display buffer */
static lv_disp_draw_buf_t s_disp_buf;
static lv_color_t s_buf1[LCD_WIDTH * LCD_HEIGHT / 10];
static lv_color_t s_buf2[LCD_WIDTH * LCD_HEIGHT / 10];

/* Display driver */
static lv_disp_drv_t s_disp_drv;
static lv_indev_drv_t s_indev_drv;

/* UI Objects */
static lv_obj_t *s_scr_main;
static lv_obj_t *s_lbl_title;
static lv_obj_t *s_lbl_status;
static lv_obj_t *s_bar_progress;

/* Timer for periodic update */
static lv_timer_t *s_update_timer;

/**
 * Display flush callback - called by LVGL when screen needs updating
 */
static void ui_lvgl_flush_cb(lv_disp_drv_t *drv, const lv_area_t *area,
                              lv_color_t *color_p)
{
    uint16_t x1 = area->x1;
    uint16_t y1 = area->y1;
    uint16_t x2 = area->x2;
    uint16_t y2 = area->y2;

    ui_display_flush(x1, y1, x2, y2, (const uint8_t *)color_p);

    lv_disp_flush_ready(drv);
}

/**
 * Input device read callback
 */
static void ui_lvgl_indev_cb(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    (void)drv;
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

/**
 * Periodic UI update timer callback
 */
static void ui_lvgl_update_cb(lv_timer_t *timer)
{
    (void)timer;
    /* Can update UI elements here periodically */
}

result_t ui_lvgl_init(void)
{
    LOG_INFO(TAG, "Initializing LVGL...");

    /* Initialize LVGL */
    lv_init();

    /* Initialize display driver */
    ui_display_init();

    /* Setup display buffer */
    lv_disp_draw_buf_init(&s_disp_buf, s_buf1, s_buf2,
                          LCD_WIDTH * LCD_HEIGHT / 10);

    /* Setup display driver */
    lv_disp_drv_init(&s_disp_drv);
    s_disp_drv.hor_res = LCD_WIDTH;
    s_disp_drv.ver_res = LCD_HEIGHT;
    s_disp_drv.flush_cb = ui_lvgl_flush_cb;
    s_disp_drv.draw_buf = &s_disp_buf;
    lv_disp_drv_register(&s_disp_drv);

    /* Setup input driver */
    ui_input_init();
    lv_indev_drv_init(&s_indev_drv);
    s_indev_drv.type = LV_INDEV_TYPE_POINTER;
    s_indev_drv.read_cb = ui_lvgl_indev_cb;
    lv_indev_drv_register(&s_indev_drv);

    /* Create main screen */
    s_scr_main = lv_scr_act();
    lv_obj_set_style_bg_color(s_scr_main, lv_color_hex(0x1a1a2e), 0);

    /* Title */
    s_lbl_title = lv_label_create(s_scr_main);
    lv_label_set_text(s_lbl_title, "Embedded Platform");
    lv_obj_set_style_text_color(s_lbl_title, lv_color_hex(0xe94560), 0);
    lv_obj_set_style_text_font(s_lbl_title, &lv_font_montserrat_20, 0);
    lv_obj_align(s_lbl_title, LV_ALIGN_TOP_MID, 0, 20);

    /* Status */
    s_lbl_status = lv_label_create(s_scr_main);
    lv_label_set_text(s_lbl_status, "Status: Running");
    lv_obj_set_style_text_color(s_lbl_status, lv_color_hex(0x16c79a), 0);
    lv_obj_align(s_lbl_status, LV_ALIGN_CENTER, 0, 0);

    /* Progress bar */
    s_bar_progress = lv_bar_create(s_scr_main);
    lv_bar_set_range(s_bar_progress, 0, 100);
    lv_bar_set_value(s_bar_progress, 0, LV_ANIM_OFF);
    lv_obj_set_width(s_bar_progress, 200);
    lv_obj_align(s_bar_progress, LV_ALIGN_BOTTOM_MID, 0, -30);

    /* Update timer */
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

#endif /* LVGL_ENABLED */
#endif /* LVGL_ENABLED guard */
