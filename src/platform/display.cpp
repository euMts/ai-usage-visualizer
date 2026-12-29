#include "display.h"
#include <initializer_list>

namespace {
ScreenPower power;
void (*readInput)(lv_indev_drv_t*, lv_indev_data_t*);

void readFiltered(lv_indev_drv_t* driver, lv_indev_data_t* data) {
    readInput(driver, data);
    const bool pressed = power.filter(data->state == LV_INDEV_STATE_PRESSED, lv_tick_get());
    data->state = pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}
}

ScreenPower& screenPower() {
    return power;
}

void observeState(const LiveState& state) {
    if (state.connection != Connection::Online) return;
    const auto& reading = state.reading;
    if (reading.clock[0]) power.setClock(reading.clock, lv_tick_get());
    bool alert = false;
    for (int percent : {reading.claude.fiveHours, reading.claude.weekly,
                        reading.codex.fiveHours, reading.codex.weekly}) {
        alert |= usageLevel(percent) >= UsageLevel::Critical;
    }
    power.setAlert(alert, lv_tick_get());
}

lv_timer_t* setupDisplay(void (*flush)(lv_disp_drv_t*, const lv_area_t*, lv_color_t*),
                         void (*read)(lv_indev_drv_t*, lv_indev_data_t*),
                         void (*configure)(lv_disp_drv_t*)) {
    lv_init();
    static lv_color_t pixels[width * 20];
    static lv_disp_draw_buf_t buffer;
    lv_disp_draw_buf_init(&buffer, pixels, nullptr, width * 20);
    static lv_disp_drv_t display;
    lv_disp_drv_init(&display);
    display.hor_res = width;
    display.ver_res = height;
    display.draw_buf = &buffer;
    display.flush_cb = flush;
    if (configure) configure(&display);
    lv_disp_drv_register(&display);

    readInput = read;
    static lv_indev_drv_t input;
    lv_indev_drv_init(&input);
    input.type = LV_INDEV_TYPE_POINTER;
    input.read_cb = readFiltered;
    lv_indev_drv_register(&input);
    return input.read_timer;
}
