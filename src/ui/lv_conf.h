/**
 * LVGL Configuration for Embedded Platform
 * 
 * Copy lv_conf_template.h from lvgl/ to this directory as lv_conf.h
 * and adjust settings as needed, OR use this minimal config.
 */
#ifndef LV_CONF_H
#define LV_CONF_H

#include <stdint.h>

/*====================
   COLOR SETTINGS
 *====================*/
#define LV_COLOR_DEPTH     16
#define LV_COLOR_16_SWAP    0

/*====================
   MEMORY SETTINGS
 *====================*/
#define LV_MEM_CUSTOM      0
#define LV_MEM_SIZE        (48 * 1024)
#define LV_MEM_ADR         0

/*====================
   HAL SETTINGS
 *====================*/
#define LV_TICK_CUSTOM      1
#define LV_TICK_CUSTOM_INCLUDE "ui/lvgl_tick.h"
#define LV_TICK_CUSTOM_SYS_TIME_EXPR (lv_tick_custom_get_ms())

#define LV_DPI_DEF          130

/*====================
   FEATURE CONFIGURATION
 *====================*/
#define LV_FONT_MONTSERRAT_14    1
#define LV_FONT_MONTSERRAT_16    1
#define LV_FONT_MONTSERRAT_20    1
#define LV_FONT_DEFAULT          &lv_font_montserrat_16

#define LV_USE_LABEL      1
#define LV_USE_BTN        1
#define LV_USE_BTNMATRIX  1
#define LV_USE_BAR        1
#define LV_USE_SLIDER     1
#define LV_USE_SWITCH     1
#define LV_USE_TEXTAREA   1
#define LV_USE_TABLE      1
#define LV_USE_TABVIEW    1
#define LV_USE_TILEVIEW   0
#define LV_USE_WIN        0
#define LV_USE_SPAN       0
#define LV_USE_MSGBOX     1
#define LV_USE_SPINNER    1
#define LV_USE_CANVAS     0

/*====================
   THEME
 *====================*/
#define LV_USE_THEME_DEFAULT    1
#define LV_THEME_DEFAULT_DARK   1

/*====================
   LOGGING
 *====================*/
#define LV_USE_LOG      1
#define LV_LOG_LEVEL    LV_LOG_LEVEL_WARN
#define LV_LOG_PRINTF   1

#endif
