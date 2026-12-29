#include "platform/display.h"
#include "platform/network.h"
#include "ui/dashboard.h"
#include "version.h"
#include <Arduino.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>

namespace {
TFT_eSPI screen;
SPIClass touchBus(VSPI);
XPT2046_Touchscreen touch(33, 36);

void flush(lv_disp_drv_t* driver, const lv_area_t* area, lv_color_t* pixels) {
    const int w = lv_area_get_width(area);
    const int h = lv_area_get_height(area);
    screen.startWrite();
    screen.setAddrWindow(area->x1, area->y1, w, h);
    screen.pushColors(&pixels->full, w * h, true);
    screen.endWrite();
    lv_disp_flush_ready(driver);
}

void readTouch(lv_indev_drv_t*, lv_indev_data_t* data) {
    if (!touch.touched()) {
        data->state = LV_INDEV_STATE_RELEASED;
        return;
    }
    const auto point = touch.getPoint();
    // Limits measured on one board.
    data->point.x = constrain(map(point.x, 195, 3809, 0, width - 1), 0, width - 1);
    data->point.y = constrain(map(point.y, 301, 3785, 0, height - 1), 0, height - 1);
    data->state = LV_INDEV_STATE_PRESSED;
}
}

void setup() {
    Serial.begin(115200);
    Serial.println("AI Usage Visualizer " APP_VERSION);
    screen.init();
    screen.setRotation(1);
    // This panel is natively landscape, so the rotation above only provides the 320 x 240 size.
    // It also expects RGB, while the library assumes BGR for this driver.
    screen.writecommand(TFT_MADCTL);
    screen.writedata(TFT_MAD_MY | TFT_MAD_RGB);
    startNetwork();
    touchBus.begin(25, 39, 32, 33);
    touch.begin(touchBus);
    touch.setRotation(1);

    setupDisplay(flush, readTouch, nullptr, true);
}

void loop() {
    static uint32_t last = millis();
    const uint32_t now = millis();
    lv_tick_inc(now - last);
    last = now;
    LiveState state;
    if (readState(state)) updateDashboard(state);
    lv_timer_handler();
    delay(8);
}
