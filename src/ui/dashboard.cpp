#include "dashboard.h"
#include "fonts.h"
#include "i18n/text.h"
#include "services/demo.h"
#include <lvgl.h>

namespace {
constexpr int light = 0xF2F5FA;
constexpr int muted = 0xB0B9CB;

lv_obj_t* panel(lv_obj_t* parent, int x, int y, int w, int h, int color, int radius) {
    auto* box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(box, x, y);
    lv_obj_set_size(box, w, h);
    lv_obj_set_style_bg_color(box, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(box, radius, 0);
    return box;
}

lv_obj_t* label(lv_obj_t* parent, int x, int y, const char* text, int color,
                const lv_font_t* font = bodyFont()) {
    auto* item = lv_label_create(parent);
    lv_obj_set_pos(item, x, y);
    lv_obj_set_style_text_color(item, lv_color_hex(color), 0);
    lv_obj_set_style_text_font(item, font, 0);
    lv_label_set_text(item, text);
    return item;
}

struct Indicator {
    Text text;
    int color;
};

Indicator indicatorFor(UsageLevel level) {
    switch (level) {
        case UsageLevel::Unused: return {Text::Unused, 0x8FD4FF};
        case UsageLevel::Good: return {Text::Good, 0x62E2AF};
        case UsageLevel::Warning: return {Text::Warning, 0xFFD16A};
        case UsageLevel::Critical: return {Text::Critical, 0xFF9B66};
        case UsageLevel::Exhausted: return {Text::Exhausted, 0xFF7888};
    }
    return {Text::Unused, muted};
}

struct Gauge {
    lv_obj_t* title;
    lv_obj_t* value;
    lv_obj_t* bar;
    lv_obj_t* state;

    void create(lv_obj_t* card, int x) {
        title = label(card, x, 29, "", muted);
        value = label(card, x + 68, 28, "", light, titleFont());
        lv_obj_set_width(value, 60);
        lv_obj_set_style_text_align(value, LV_TEXT_ALIGN_RIGHT, 0);
        bar = lv_bar_create(card);
        lv_obj_set_pos(bar, x, 51);
        lv_obj_set_size(bar, 128, 6);
        lv_obj_set_style_bg_color(bar, lv_color_hex(0x343E50), 0);
        lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_INDICATOR);
        lv_obj_set_style_radius(bar, 3, 0);
        lv_obj_set_style_radius(bar, 3, LV_PART_INDICATOR);
        state = label(card, x, 60, "", muted);
    }

    void clear() {
        lv_label_set_text(value, "--");
        lv_label_set_text(state, "");
        lv_bar_set_value(bar, 0, LV_ANIM_OFF);
    }

    void update(int percent) {
        const auto indicator = indicatorFor(usageLevel(percent));
        lv_label_set_text_fmt(value, "%d%%", percent);
        lv_label_set_text_static(state, tr(indicator.text));
        lv_obj_set_style_text_color(state, lv_color_hex(indicator.color), 0);
        lv_obj_set_style_bg_color(bar, lv_color_hex(indicator.color), LV_PART_INDICATOR);
        lv_bar_set_value(bar, percent, LV_ANIM_OFF);
    }
};

struct Card {
    Gauge hours;
    Gauge week;

    void create(lv_obj_t* screen, int y, const char* name, int accent) {
        auto* card = panel(screen, 10, y, 300, 83, 0x1B2331, 10);
        panel(card, 13, 10, 9, 9, accent, 5);
        label(card, 30, 4, name, light, titleFont());
        hours.create(card, 13);
        week.create(card, 159);
    }

    void translate() {
        lv_label_set_text_static(hours.title, tr(Text::FiveHours));
        lv_label_set_text_static(week.title, tr(Text::Week));
    }

    void clear() {
        hours.clear();
        week.clear();
    }

    void update(const Usage& usage) {
        hours.update(usage.fiveHours);
        week.update(usage.weekly);
    }
};

Card claude, codex;
bool liveMode;
LiveState lastState{};
lv_obj_t* heading;
lv_obj_t* languageLabel;
lv_obj_t* actionLabel;
lv_obj_t* settingsTitle;
lv_obj_t* backLabel;
lv_obj_t* wifiSources;
lv_obj_t* status;
lv_obj_t* timestamp;
unsigned scenario = 0;
lv_obj_t* settings;
lv_obj_t* address;
lv_obj_t* credentials;
lv_obj_t* hint;
bool firstUpdate = true;
bool waitingForApi = false;

void translateLabels() {
    lv_label_set_text_static(languageLabel, tr(Text::LanguageCode));
    claude.translate();
    codex.translate();
    if (liveMode) {
        lv_label_set_text_static(actionLabel, tr(Text::OpenSettings));
        lv_label_set_text_static(settingsTitle, tr(Text::Settings));
        lv_label_set_text_static(backLabel, tr(Text::Back));
        lv_label_set_text_static(wifiSources, tr(Text::WifiSources));
    } else {
        lv_label_set_text_static(heading, tr(Text::Simulated));
        lv_label_set_text_fmt(actionLabel, LV_SYMBOL_REFRESH "  %s", tr(Text::NextScenario));
    }
}

void toggleSettings(lv_event_t*) {
    if (lv_obj_has_flag(settings, LV_OBJ_FLAG_HIDDEN)) {
        lv_obj_clear_flag(settings, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(settings, LV_OBJ_FLAG_HIDDEN);
    }
}

void createSettings(lv_obj_t* screen) {
    settings = panel(screen, 0, 0, 320, 240, 0x0D121C, 0);
    settingsTitle = label(settings, 13, 11, "", light, titleFont());
    auto* back = panel(settings, 213, 4, 97, 34, 0x263247, 8);
    backLabel = label(back, 0, 0, "", light);
    lv_obj_center(backLabel);
    lv_obj_add_event_cb(back, toggleSettings, LV_EVENT_CLICKED, nullptr);
    auto* box = panel(settings, 10, 49, 300, 134, 0x1B2331, 10);
    hint = label(box, 13, 14, "", muted);
    address = label(box, 13, 46, "", light, titleFont());
    credentials = label(box, 13, 94, "", muted);
    wifiSources = label(settings, 13, 200, "", muted);
}

const char* connectionText(Connection connection) {
    switch (connection) {
        case Connection::NeedWifi: return tr(Text::NeedWifi);
        case Connection::Connecting: return tr(Text::Connecting);
        case Connection::NeedApi: return tr(Text::NeedApi);
        case Connection::Loading: return tr(Text::Loading);
        case Connection::Online: return tr(Text::Online);
        case Connection::Offline: return tr(Text::Offline);
        case Connection::Unauthorized: return tr(Text::Unauthorized);
        case Connection::InvalidData: return tr(Text::InvalidData);
        case Connection::StorageError: return tr(Text::StorageError);
    }
    return "";
}

void refresh() {
    translateLabels();
    const auto& sample = demoSnapshot(scenario);
    claude.update(sample.claude);
    codex.update(sample.codex);
    lv_label_set_text_fmt(timestamp, tr(Text::UpdatedAt), sample.time);
    lv_label_set_text(status, tr(sample.online ? Text::Online : Text::Offline));
    lv_obj_set_style_text_color(status, lv_color_hex(sample.online ? 0x62E2AF : 0xFFA38B), 0);
}

void toggle(lv_event_t*) {
    scenario = nextSnapshot(scenario);
    refresh();
}

void changeLanguage(lv_event_t*) {
    setLanguage(language() == Language::English ? Language::Portuguese : Language::English);
    if (liveMode) {
        updateDashboard(lastState);
    } else {
        refresh();
    }
}
}

void createDashboard(bool live) {
    liveMode = live;
    auto* screen = lv_scr_act();
    lv_obj_remove_style_all(screen);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x0D121C), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    heading = label(screen, 13, 11, live ? "AI Usage" : "", muted);
    auto* languageButton = panel(screen, 126, 4, 50, 34, 0x263247, 8);
    languageLabel = label(languageButton, 0, 0, "", light);
    lv_obj_center(languageLabel);
    lv_obj_add_event_cb(languageButton, changeLanguage, LV_EVENT_CLICKED, nullptr);
    auto* button = panel(screen, 184, 4, 126, 34, 0x263247, 8);
    actionLabel = label(button, 0, 0, "", light);
    lv_obj_center(actionLabel);
    lv_obj_add_event_cb(button, live ? toggleSettings : toggle, LV_EVENT_CLICKED, nullptr);

    claude.create(screen, 42, "Claude Code", 0xFF996C);
    codex.create(screen, 130, "OpenAI Codex", 0x67CCFA);
    timestamp = label(screen, 13, 216, "", muted);
    status = label(screen, 232, 216, "", light);
    if (live) {
        createSettings(screen);
        updateDashboard({});
    } else {
        refresh();
    }
}

void updateDashboard(const LiveState& state) {
    lastState = state;
    translateLabels();
    const auto& reading = state.reading;
    if (reading.time[0]) {
        claude.update(reading.claude);
        codex.update(reading.codex);
        lv_label_set_text_fmt(timestamp, tr(Text::UpdatedAt), reading.time);
    } else {
        claude.clear();
        codex.clear();
        lv_label_set_text(timestamp, tr(Text::NoReading));
    }
    lv_label_set_text(status, connectionText(state.connection));
    lv_obj_align(status, LV_ALIGN_BOTTOM_RIGHT, -13, -5);
    const bool online = state.connection == Connection::Online;
    lv_obj_set_style_text_color(status, lv_color_hex(online ? 0x62E2AF : 0xFFA38B), 0);

    if (state.address[0]) {
        lv_label_set_text(hint, tr(Text::OpenAddress));
        lv_label_set_text_fmt(address, "http://%s", state.address);
        lv_label_set_text_fmt(credentials, "admin  /  %s", state.password);
        if (firstUpdate) waitingForApi = state.connection == Connection::NeedApi;
        if ((firstUpdate && !waitingForApi) || (waitingForApi && state.connection == Connection::Online)) {
            waitingForApi = false;
            lv_obj_add_flag(settings, LV_OBJ_FLAG_HIDDEN);
        }
        firstUpdate = false;
    } else {
        lv_label_set_text(hint, tr(Text::WifiNetwork));
        lv_label_set_text(address, connectionText(state.connection));
        lv_label_set_text(credentials, tr(state.connection == Connection::NeedWifi ?
                          Text::ProvideWifi : Text::CheckWifi));
    }
}
