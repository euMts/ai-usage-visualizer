#include "fonts.h"

LV_FONT_DECLARE(accents_16)
LV_FONT_DECLARE(accents_18)

namespace {
// LVGL's built-in fonts only cover ASCII. Copying them keeps their metrics
// and adds the accented letters as a fallback.
lv_font_t withFallback(lv_font_t font, const lv_font_t& fallback) {
    font.fallback = &fallback;
    return font;
}
}

const lv_font_t* bodyFont() {
    static const lv_font_t font = withFallback(lv_font_montserrat_16, accents_16);
    return &font;
}

const lv_font_t* titleFont() {
    static const lv_font_t font = withFallback(lv_font_montserrat_18, accents_18);
    return &font;
}
