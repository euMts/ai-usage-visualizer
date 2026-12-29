#pragma once
#define LV_CONF_H

#define LV_COLOR_DEPTH 16
// Objects are mostly pointers, which take twice the space in the simulator.
#if __SIZEOF_POINTER__ == 8
#define LV_MEM_SIZE (96U * 1024U)
#else
#define LV_MEM_SIZE (48U * 1024U)
#endif
#define LV_FONT_MONTSERRAT_14 0
#define LV_FONT_DEFAULT &lv_font_montserrat_16
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_18 1
#define LV_USE_LOG 0
#define LV_USE_THEME_DEFAULT 0
#define LV_USE_THEME_BASIC 0
#define LV_USE_THEME_MONO 0
#define LV_USE_ANIMIMG 0
#define LV_USE_CANVAS 0
#define LV_USE_CHART 0
#define LV_USE_METER 0
#define LV_USE_TABLE 0
#define LV_USE_IMGBTN 0
#define LV_USE_CALENDAR 0
#define LV_USE_KEYBOARD 0
#define LV_USE_SPINNER 0
#define LV_USE_DEMO_WIDGETS 0
