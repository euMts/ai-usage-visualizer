#include "platform/display.h"
#include "platform/network.h"
#include "ui/dashboard.h"
#include "version.h"
#include <Arduino.h>
#include <Preferences.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>

namespace {
TFT_eSPI screen;
SPIClass touchBus(VSPI);
XPT2046_Touchscreen touch(33, 36);
Preferences displayStorage;
constexpr int backlightChannel = 0;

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
    const int x = constrain(map(point.x, 195, 3809, 0, width - 1), 0, width - 1);
    const int y = constrain(map(point.y, 301, 3785, 0, height - 1), 0, height - 1);
    const bool rotated = screenPower().current().rotated;
    data->point.x = rotated ? width - 1 - x : x;
    data->point.y = rotated ? height - 1 - y : y;
    data->state = LV_INDEV_STATE_PRESSED;
}

// This panel is natively landscape. The two values are half a turn apart.
void applyRotation(bool rotated) {
    screen.writecommand(TFT_MADCTL);
    screen.writedata((rotated ? TFT_MAD_MX : TFT_MAD_MY) | TFT_MAD_BGR);
}

DisplaySettings loadSettings() {
    DisplaySettings settings;
    settings.brightness = displayStorage.getUChar("brightness", settings.brightness);
    settings.timeoutS = displayStorage.getUShort("timeout", settings.timeoutS);
    settings.rotated = displayStorage.getBool("rotated", settings.rotated);
    settings.dimAtNight = displayStorage.getBool("night", settings.dimAtNight);
    settings.nightStart = displayStorage.getUChar("nightStart", settings.nightStart);
    settings.nightEnd = displayStorage.getUChar("nightEnd", settings.nightEnd);
    settings.wakeOnAlert = displayStorage.getBool("alert", settings.wakeOnAlert);
    return sanitize(settings);
}

// Called only when the user changes a value.
void saveSettings(const DisplaySettings& settings) {
    const bool turned = settings.rotated != screenPower().current().rotated;
    screenPower().configure(settings, lv_tick_get());
    if (turned) {
        applyRotation(settings.rotated);
        lv_obj_invalidate(lv_scr_act());
    }
    displayStorage.putUChar("brightness", settings.brightness);
    displayStorage.putUShort("timeout", settings.timeoutS);
    displayStorage.putBool("rotated", settings.rotated);
    displayStorage.putBool("night", settings.dimAtNight);
    displayStorage.putUChar("nightStart", settings.nightStart);
    displayStorage.putUChar("nightEnd", settings.nightEnd);
    displayStorage.putBool("alert", settings.wakeOnAlert);
}

void restart() {
    ESP.restart();
}

BoardStatus boardStatus() {
    return {static_cast<uint32_t>(esp_timer_get_time() / 1000000), ESP.getFreeHeap()};
}

void updateBacklight() {
    static int applied = -1;
    const int level = screenPower().level();
    if (level == applied) return;
    applied = level;
    ledcWrite(backlightChannel, level * 255 / 100);
}
}

void setup() {
    Serial.begin(115200);
    Serial.println("AI Usage Visualizer " APP_VERSION);
    screen.init();
    screen.setRotation(1);
    displayStorage.begin("display");
    const auto settings = loadSettings();
    // The rotation above only provides the 320 x 240 size.
    applyRotation(settings.rotated);
    // This is not a genuine ILI9341: colors come out inverted, and washed out until the gamma
    // curve is selected again. See https://github.com/Bodmer/TFT_eSPI/issues/2985.
    screen.invertDisplay(true);
    screen.writecommand(ILI9341_GAMMASET);
    screen.writedata(2);
    delay(120);
    screen.writecommand(ILI9341_GAMMASET);
    screen.writedata(1);
    ledcSetup(backlightChannel, 5000, 8);
    ledcAttachPin(TFT_BL, backlightChannel);
    startNetwork();
    touchBus.begin(25, 39, 32, 33);
    touch.begin(touchBus);
    touch.setRotation(1);

    setupDisplay(flush, readTouch);
    screenPower().configure(settings, lv_tick_get());
    createDashboard(true, settings, {saveSettings, requestHotspot, restart, boardStatus});
}

void loop() {
    static uint32_t last = millis();
    const uint32_t now = millis();
    lv_tick_inc(now - last);
    last = now;
    LiveState state;
    if (readState(state)) {
        updateDashboard(state);
        observeState(state);
    }
    screenPower().tick(lv_tick_get());
    updateBacklight();
    lv_timer_handler();
    delay(8);
}
