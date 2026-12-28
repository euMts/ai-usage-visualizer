#pragma once
#include <lvgl.h>

constexpr int width = 320;
constexpr int height = 240;

lv_timer_t* setupDisplay(void (*flush)(lv_disp_drv_t*, const lv_area_t*, lv_color_t*),
                         void (*read)(lv_indev_drv_t*, lv_indev_data_t*),
                         void (*configure)(lv_disp_drv_t*) = nullptr, bool live = false);
