#pragma once
#include "services/live.h"
#include "services/screen.h"
#include <lvgl.h>

constexpr int width = 320;
constexpr int height = 240;

// Creates the LVGL display and input. Every touch goes through ScreenPower first.
lv_timer_t* setupDisplay(void (*flush)(lv_disp_drv_t*, const lv_area_t*, lv_color_t*),
                         void (*read)(lv_indev_drv_t*, lv_indev_data_t*),
                         void (*configure)(lv_disp_drv_t*) = nullptr);

ScreenPower& screenPower();
// Tells the screen about the time of day and high usage.
void observeState(const LiveState& state);
