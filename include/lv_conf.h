// Minimal LVGL 9 configuration. Anything not set here uses the LVGL default.
#ifndef LV_CONF_H
#define LV_CONF_H

#define LV_COLOR_DEPTH 16
#define LV_MEM_SIZE (96U * 1024U)
#define LV_DEF_REFR_PERIOD 20
#define LV_DPI_DEF 200
#define LV_USE_LOG 0

// Built-in fonts are ASCII only. Text from the phone uses the latin fonts in src/fonts.
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_20 1
#define LV_FONT_MONTSERRAT_28 1
#define LV_FONT_MONTSERRAT_48 1
#define LV_FONT_DEFAULT &lv_font_montserrat_16

#define LV_USE_THEME_DEFAULT 1
#define LV_THEME_DEFAULT_DARK 1

#endif
