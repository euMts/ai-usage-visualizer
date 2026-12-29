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
    if (settings.nightStart > 23 || settings.nightEnd > 23 || settings.nightStart == settings.nightEnd) {
        settings.nightStart = defaults.nightStart;
        settings.nightEnd = defaults.nightEnd;
    }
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
    if (minutes < 0) return;
    while (now - minuteStart >= 60000) {
        minutes = (minutes + 1) % 1440;
        minuteStart += 60000;
    }
}

void ScreenPower::setClock(const char* time, uint32_t now) {
    minutes = ((time[0] - '0') * 10 + time[1] - '0') * 60 + (time[3] - '0') * 10 + time[4] - '0';
    minuteStart = now;
}

void ScreenPower::setAlert(bool active, uint32_t now) {
    if (active && !alert && settings.wakeOnAlert) {
        on = true;
        lastTouch = now;
    }
    alert = active;
}

// The end hour is already day. The night may cross midnight.
bool ScreenPower::isNight() const {
    if (minutes < 0) return false;
    const int hour = minutes / 60;
    const bool started = hour >= settings.nightStart, ended = hour >= settings.nightEnd;
    return settings.nightStart < settings.nightEnd ? started && !ended : started || !ended;
}

uint8_t ScreenPower::level() const {
    if (!on) return 0;
    return settings.dimAtNight && isNight() ? brightnessLevels[0] : settings.brightness;
}
