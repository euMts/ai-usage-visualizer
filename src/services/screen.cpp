#include "screen.h"

namespace {
template <typename T, size_t count>
bool contains(const T (&values)[count], T value) {
    for (auto item : values) {
        if (item == value) return true;
    }
    return false;
}
}

DisplaySettings sanitize(DisplaySettings settings) {
    const DisplaySettings defaults;
    if (!contains(brightnessLevels, settings.brightness)) settings.brightness = defaults.brightness;
    if (!contains(screenTimeouts, settings.timeoutS)) settings.timeoutS = defaults.timeoutS;
    return settings;
}

void ScreenPower::configure(DisplaySettings value, uint32_t now) {
    settings = sanitize(value);
    lastTouch = now;
    on = true;
}

bool ScreenPower::filter(bool pressed, uint32_t now) {
    if (!pressed) {
        swallow = false;
        return false;
    }
    lastTouch = now;
    if (!on) {
        on = true;
        swallow = true;
    }
    return !swallow;
}

void ScreenPower::tick(uint32_t now) {
    if (settings.timeoutS && now - lastTouch >= settings.timeoutS * 1000U) on = false;
}

void ScreenPower::setAlert(bool active, uint32_t now) {
    if (active && !alert && settings.wakeOnAlert) {
        on = true;
        lastTouch = now;
    }
    alert = active;
}

uint8_t ScreenPower::level() const {
    return on ? settings.brightness : 0;
}
