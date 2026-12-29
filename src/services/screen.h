#pragma once
#include <cstddef>
#include <cstdint>

struct DisplaySettings {
    uint8_t brightness = 80;   // Percent.
    uint16_t timeoutS = 0;     // Zero keeps the screen on.
    bool rotated = false;      // Upside down, for a cable on the other side.
    bool dimAtNight = false;
    uint8_t nightStart = 22;   // Hours from 0 to 23, never equal.
    uint8_t nightEnd = 7;
    bool wakeOnAlert = false;  // Lights the screen when the usage gets high.
};

constexpr size_t settingChoices = 4;
constexpr uint8_t brightnessLevels[settingChoices] = {20, 50, 80, 100};
constexpr uint16_t screenTimeouts[settingChoices] = {30, 60, 300, 0};

// Returns the settings, replacing each unsupported value with its default.
DisplaySettings sanitize(DisplaySettings settings);

// Decides the backlight level and hides the touch that only wakes the screen.
// now is the 32-bit LVGL tick. Only differences are used, so it may wrap.
class ScreenPower {
public:
    void configure(DisplaySettings settings, uint32_t now);
    // Returns whether the interface may see this touch as pressed.
    bool filter(bool pressed, uint32_t now);
    void tick(uint32_t now);
    // Local time as HH:MM. It keeps running between calls.
    void setClock(const char* time, uint32_t now);
    // Only the start of an alert lights the screen, so a long one does not keep it on.
    void setAlert(bool active, uint32_t now);
    uint8_t level() const;
    const DisplaySettings& current() const { return settings; }

private:
    bool isNight() const;

    DisplaySettings settings;
    uint32_t lastTouch = 0;
    bool on = true;
    bool swallow = false;
    bool alert = false;
    int minutes = -1;  // Since midnight. Negative while unknown.
    uint32_t minuteStart = 0;
};
