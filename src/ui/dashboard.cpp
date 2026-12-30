#include "dashboard.h"
#include "fonts.h"
#include "i18n/text.h"
#include "services/demo.h"
#include "version.h"
#include <cstdint>
#include <cstring>
#include <lvgl.h>
#include <vector>

namespace {
// Strong colors on black: pastel tones are hard to tell apart on the panel of the board.
constexpr int background = 0x000000;
constexpr int surface = 0x181C20;
constexpr int control = 0x303840;
constexpr int light = 0xFFFFFF;
constexpr int muted = 0xC8CCD0;
constexpr int faint = 0x90989F;
constexpr int green = 0x00E060;
constexpr int yellow = 0xFFC800;
constexpr int orange = 0xFF8820;
constexpr int red = 0xFF5040;
constexpr int blue = 0x30B0FF;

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

// Labels that follow the language.
struct Translation {
    lv_obj_t* item;
    Text text;
};
std::vector<Translation> translations;

lv_obj_t* label(lv_obj_t* parent, int x, int y, Text text, int color, const lv_font_t* font = bodyFont()) {
    auto* item = label(parent, x, y, "", color, font);
    translations.push_back({item, text});
    return item;
}

template <typename Caption>
lv_obj_t* button(lv_obj_t* parent, int x, int y, int w, int h, Caption text, lv_event_cb_t action,
                 void* data = nullptr, lv_obj_t** caption = nullptr) {
    auto* box = panel(parent, x, y, w, h, control, 8);
    auto* item = label(box, 0, 0, text, light);
    lv_obj_center(item);
    lv_obj_add_event_cb(box, action, LV_EVENT_CLICKED, data);
    lv_obj_set_ext_click_area(box, 3);  // Half the gap between buttons.
    if (caption) *caption = item;
    return box;
}

struct Indicator {
    Text text;
    int color;
};

Indicator indicatorFor(UsageLevel level) {
    switch (level) {
        case UsageLevel::Unused: return {Text::Unused, blue};
        case UsageLevel::Good: return {Text::Good, green};
        case UsageLevel::Warning: return {Text::Warning, yellow};
        case UsageLevel::Critical: return {Text::Critical, orange};
        case UsageLevel::Exhausted: return {Text::Exhausted, red};
    }
    return {Text::Unused, muted};
}

struct Gauge {
    lv_obj_t* value;
    lv_obj_t* bar;
    lv_obj_t* state;

    void create(lv_obj_t* card, int x, Text title) {
        label(card, x, 29, title, muted);
        value = label(card, x + 68, 28, "", light, titleFont());
        lv_obj_set_width(value, 60);
        lv_obj_set_style_text_align(value, LV_TEXT_ALIGN_RIGHT, 0);
        bar = lv_bar_create(card);
        lv_obj_set_pos(bar, x, 51);
        lv_obj_set_size(bar, 128, 6);
        lv_obj_set_style_bg_color(bar, lv_color_hex(control), 0);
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
        auto* card = panel(screen, 10, y, 300, 83, surface, 10);
        panel(card, 13, 10, 9, 9, accent, 5);
        label(card, 30, 4, name, light, titleFont());
        hours.create(card, 13, Text::FiveHours);
        week.create(card, 159, Text::Week);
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

enum Page { Home, Network, Update, Screen, Options, Board, Hotspot, pageCount };
constexpr Text pageTitles[pageCount] = {Text::Settings, Text::NetworkPage, Text::UpdatePage,
                                        Text::ScreenPage, Text::OptionsPage, Text::BoardPage,
                                        Text::HotspotPage};

struct Choice {
    lv_obj_t* box;
    lv_obj_t* caption;

    void select(bool selected, int color = blue) {
        lv_obj_set_style_bg_color(box, lv_color_hex(selected ? color : control), 0);
        lv_obj_set_style_text_color(caption, lv_color_hex(selected ? background : light), 0);
    }
};

// An action that only happens on a second touch, within a few seconds.
struct Confirmation {
    Text name;
    Choice choice;
    bool armed;
    uint32_t since;

    bool pending() {
        if (armed && lv_tick_elaps(since) > 4000) armed = false;
        return armed;
    }

    bool touch() {
        const bool confirmed = pending();
        armed = !confirmed;
        since = lv_tick_get();
        return confirmed;
    }

    void update() {
        lv_label_set_text_static(choice.caption, tr(pending() ? Text::Confirm : name));
        choice.select(armed, yellow);
    }
};

Card claude, codex;
bool liveMode;
DisplaySettings settings;
UiActions actions;
LiveState lastState{};
unsigned scenario = 0;
bool firstUpdate = true;
bool waitingForApi = false;
bool hotspotOffered = false;
Page currentPage = Home;
lv_obj_t* pages[pageCount];
lv_obj_t* pageNumbers[pageCount];  // Home has none.
lv_obj_t* status;
lv_obj_t* timestamp;
lv_obj_t* address;
lv_obj_t* password;
lv_obj_t* apiKey;
lv_obj_t* networkStatus;
lv_obj_t* hint;
lv_obj_t* hotspotName;
lv_obj_t* hotspotPassword;
lv_obj_t* uptime;
lv_obj_t* freeMemory;
lv_obj_t* updateNotice;
lv_obj_t* scenarioButton;  // Only in the simulator.
lv_obj_t* latestVersion;
lv_obj_t* updateStatus;
Choice brightnessChoices[settingChoices];
Choice timeoutChoices[settingChoices];
Choice alertChoice, hotspotChoice;
Confirmation restartAction{Text::Restart};
Confirmation updateAction{Text::Check};

void updateBoard() {
    const auto board = actions.boardStatus();
    const auto part = [&](uint32_t unit, uint32_t limit) {
        return static_cast<unsigned long>(board.uptimeS / unit % limit);
    };
    lv_label_set_text_fmt(uptime, "%lu d %02lu:%02lu", part(86400, UINT32_MAX), part(3600, 24), part(60, 60));
    lv_label_set_text_fmt(freeMemory, "%lu KB", static_cast<unsigned long>(board.freeMemory / 1024));
    restartAction.update();
}

void setVisible(lv_obj_t* item, bool visible) {
    if (visible) {
        lv_obj_clear_flag(item, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(item, LV_OBJ_FLAG_HIDDEN);
    }
}

bool updateBusy() {
    const auto step = lastState.update.step;
    return step == UpdateStep::Checking || step == UpdateStep::Downloading || step == UpdateStep::Restarting;
}

void showUpdate() {
    const auto& update = lastState.update;
    lv_label_set_text(latestVersion, update.version[0] ? update.version + 1 : "--");
    if (update.step == UpdateStep::Downloading) {
        lv_label_set_text_fmt(updateStatus, tr(Text::UpdateDownloading), update.percent);
    } else {
        const Text text = update.step == UpdateStep::Checking ? Text::UpdateChecking
            : update.step == UpdateStep::NoRelease ? Text::UpdateNoRelease
            : update.step == UpdateStep::Current ? Text::UpdateCurrent
            : update.step == UpdateStep::Available ? Text::UpdateAvailable
            : update.step == UpdateStep::Restarting ? Text::UpdateRestarting
            : update.step == UpdateStep::Failed ? Text::UpdateFailed : Text::UpdateIdle;
        lv_label_set_text_static(updateStatus, tr(text));
    }
    const bool available = update.step == UpdateStep::Available;
    updateAction.name = available ? Text::Install : Text::Check;
    if (!available) updateAction.armed = false;
    updateAction.update();
    setVisible(updateAction.choice.box, !updateBusy());
    setVisible(updateNotice, available);
    if (scenarioButton) setVisible(scenarioButton, !available);
}

void show(Page page) {
    currentPage = page;
    for (int i = 0; i < pageCount; ++i) setVisible(pages[i], i == page);
    updateBoard();
    showUpdate();
}

void openPage(lv_event_t* event) {
    show(static_cast<Page>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event))));
}

void* pageData(int page) {
    return reinterpret_cast<void*>(static_cast<intptr_t>(page));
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

void updateNetwork() {
    const bool connected = lastState.address[0];
    if (connected) {
        lv_label_set_text_fmt(address, "http://%s", lastState.address);
    } else {
        lv_label_set_text_static(address, "--");
    }
    lv_label_set_text(password, connected ? lastState.password : "--");
    lv_label_set_text_static(apiKey, tr(lastState.hasKey ? Text::KeySaved : Text::KeyMissing));
    lv_label_set_text_static(networkStatus, connectionText(lastState.connection));
    lv_label_set_text_static(hint, tr(connected ? Text::OpenAddress :
        lastState.connection == Connection::NeedWifi ? Text::ProvideWifi : Text::CheckWifi));
    const bool hotspot = lastState.hotspot[0];
    lv_label_set_text_static(hotspotChoice.caption, tr(hotspot ? Text::Yes : Text::No));
    hotspotChoice.select(hotspot);
    lv_label_set_text(hotspotName, hotspot ? lastState.hotspot : "--");
    lv_label_set_text(hotspotPassword, hotspot ? lastState.password : "--");
}

void updateSettings() {
    for (size_t i = 0; i < settingChoices; ++i) {
        brightnessChoices[i].select(brightnessLevels[i] == settings.brightness);
        timeoutChoices[i].select(screenTimeouts[i] == settings.timeoutS);
    }
    lv_label_set_text_static(timeoutChoices[settingChoices - 1].caption, tr(Text::Never));
    lv_label_set_text_static(alertChoice.caption, tr(settings.wakeOnAlert ? Text::Yes : Text::No));
    alertChoice.select(settings.wakeOnAlert);
}

void showScenario() {
    const auto& sample = demoSnapshot(scenario);
    claude.update(sample.claude);
    codex.update(sample.codex);
    lv_label_set_text_fmt(timestamp, tr(Text::UpdatedAt), sample.time);
    lv_label_set_text_static(status, tr(sample.online ? Text::Online : Text::Offline));
    lv_obj_set_style_text_color(status, lv_color_hex(sample.online ? green : red), 0);
}

void refresh() {
    for (const auto& entry : translations) lv_label_set_text_static(entry.item, tr(entry.text));
    for (int i = Network; i < pageCount; ++i) {
        lv_label_set_text_fmt(pageNumbers[i], tr(Text::PageNumber), i, pageCount - 1);
    }
    updateSettings();
    updateBoard();
    showUpdate();
    if (liveMode) {
        updateDashboard(lastState);
    } else {
        showScenario();
        updateNetwork();
    }
}

void applySettings(const DisplaySettings& next) {
    settings = next;
    updateSettings();
    actions.saveSettings(settings);
}

// The event data points to the chosen value.
void chooseBrightness(lv_event_t* event) {
    auto next = settings;
    next.brightness = *static_cast<const uint8_t*>(lv_event_get_user_data(event));
    applySettings(next);
}

void chooseTimeout(lv_event_t* event) {
    auto next = settings;
    next.timeoutS = *static_cast<const uint16_t*>(lv_event_get_user_data(event));
    applySettings(next);
}

template <bool DisplaySettings::*field>
void toggleSetting(lv_event_t*) {
    auto next = settings;
    next.*field = !(next.*field);
    applySettings(next);
}

void touchRestart(lv_event_t*) {
    if (restartAction.touch()) actions.restart();
    updateBoard();
}

void toggleHotspot(lv_event_t*) {
    const bool on = !lastState.hotspot[0];
    if (liveMode) {
        actions.setHotspot(on);
    } else {
        strcpy(lastState.hotspot, on ? "AI-Usage-0000" : "");
        updateNetwork();
    }
}

// Only installing needs a second touch.
void touchUpdate(lv_event_t*) {
    const bool install = lastState.update.step == UpdateStep::Available;
    if (!install || updateAction.touch()) {
        if (liveMode) {
            actions.update(install);
        } else {
            lastState.update = UpdateState{install ? UpdateStep::Idle : UpdateStep::Available, "v1.0.0", 0};
        }
    }
    showUpdate();
}

void nextScenario(lv_event_t*) {
    scenario = nextSnapshot(scenario);
    showScenario();
}

void changeLanguage(lv_event_t*) {
    setLanguage(language() == Language::English ? Language::Portuguese : Language::English);
    refresh();
}

lv_obj_t* createPage(int page) {
    auto* box = pages[page] = panel(lv_scr_act(), 0, 0, 320, 240, background, 0);
    if (page != Home) {
        const int next = page + 1 < pageCount ? page + 1 : Network;
        label(box, 13, 1, pageTitles[page], light, titleFont());
        pageNumbers[page] = label(box, 13, 21, "", faint);
        button(box, 122, 4, 94, 34, pageTitles[next], openPage, pageData(next));
        button(box, 226, 4, 84, 34, Text::Back, openPage, pageData(Home));
    }
    return box;
}

void createHome() {
    auto* page = createPage(Home);
    if (liveMode) {
        label(page, 13, 3, "euMts/ai-usage-visualizer", muted);
    } else {
        label(page, 13, 3, Text::Simulated, muted);
        scenarioButton = button(page, 184, 4, 34, 34, LV_SYMBOL_REFRESH, nextScenario);
    }
    label(page, 13, 21, "v" APP_VERSION, faint);
    button(page, 226, 4, 84, 34, Text::Settings, openPage, pageData(Network));
    // Only while there is a new version. The touch area also covers the line above.
    lv_obj_t* caption;
    updateNotice = button(page, 114, 4, 104, 36, Text::UpdateAvailable, openPage, pageData(Update), &caption);
    lv_obj_set_style_bg_opa(updateNotice, LV_OPA_TRANSP, 0);
    lv_obj_set_style_text_color(caption, lv_color_hex(blue), 0);
    lv_obj_align(caption, LV_ALIGN_TOP_RIGHT, 0, 17);
    claude.create(page, 42, "Claude Code", orange);
    codex.create(page, 130, "OpenAI Codex", blue);
    timestamp = label(page, 13, 216, "", muted);
    status = label(page, 0, 0, "", light);
    lv_obj_align(status, LV_ALIGN_BOTTOM_RIGHT, -13, -5);
}

lv_obj_t* detail(lv_obj_t* page, int y, Text name, const char* value = "") {
    label(page, 13, y, name, muted);
    return label(page, 140, y, value, light);
}

void createNetwork() {
    auto* page = createPage(Network);
    address = detail(page, 50, Text::Address);
    detail(page, 77, Text::User, "admin");
    password = detail(page, 104, Text::Password);
    apiKey = detail(page, 131, Text::ApiKey);
    networkStatus = detail(page, 158, Text::Status);
    hint = label(page, 13, 194, "", muted);
}

void createHotspot() {
    auto* page = createPage(Hotspot);
    label(page, 13, 55, Text::HotspotSwitch, light);
    hotspotChoice.box = button(page, 226, 46, 84, 38, "", toggleHotspot, nullptr, &hotspotChoice.caption);
    hotspotName = detail(page, 94, Text::WifiName);
    hotspotPassword = detail(page, 119, Text::Password);
    detail(page, 144, Text::Address, "http://192.168.4.1");
    detail(page, 169, Text::User, "admin");
    label(page, 13, 197, Text::HotspotHint, muted);
}

void createScreen() {
    auto* page = createPage(Screen);
    label(page, 13, 46, Text::Brightness, light);
    label(page, 13, 114, Text::TurnOff, light);
    for (size_t i = 0; i < settingChoices; ++i) {
        const int x = 10 + static_cast<int>(i) * 76;
        auto& brightness = brightnessChoices[i];
        brightness.box = button(page, x, 67, 72, 38, "", chooseBrightness,
                                const_cast<uint8_t*>(&brightnessLevels[i]), &brightness.caption);
        lv_label_set_text_fmt(brightness.caption, "%d%%", brightnessLevels[i]);
        auto& timeout = timeoutChoices[i];
        const int seconds = screenTimeouts[i];
        timeout.box = button(page, x, 135, 72, 38, "", chooseTimeout,
                             const_cast<uint16_t*>(&screenTimeouts[i]), &timeout.caption);
        lv_label_set_text_fmt(timeout.caption, seconds < 60 ? "%d s" : "%d min", seconds < 60 ? seconds : seconds / 60);
    }
    label(page, 13, 186, Text::TurnOffHint, muted);
}

void createOptions() {
    auto* page = createPage(Options);
    label(page, 13, 59, Text::RotateScreen, light);
    button(page, 226, 50, 84, 38, Text::Rotate, toggleSetting<&DisplaySettings::rotated>);
    label(page, 13, 106, Text::WakeOnAlert, light);
    alertChoice.box = button(page, 226, 97, 84, 38, "", toggleSetting<&DisplaySettings::wakeOnAlert>,
                             nullptr, &alertChoice.caption);
    label(page, 13, 153, Text::InterfaceLanguage, light);
    button(page, 226, 144, 84, 38, Text::LanguageCode, changeLanguage);
}

void createBoard() {
    auto* page = createPage(Board);
    detail(page, 44, Text::Version, APP_VERSION);
    uptime = detail(page, 65, Text::Uptime);
    freeMemory = detail(page, 86, Text::FreeMemory);
    detail(page, 107, Text::CreatedBy, "github.com/euMts");
    detail(page, 128, Text::Repository, "ai-usage-visualizer");
    label(page, 13, 163, Text::RestartBoard, light);
    restartAction.choice.box = button(page, 200, 154, 110, 38, "", touchRestart, nullptr, &restartAction.choice.caption);
}

void createUpdate() {
    auto* page = createPage(Update);
    detail(page, 50, Text::Installed, APP_VERSION);
    latestVersion = detail(page, 77, Text::Latest);
    updateStatus = detail(page, 104, Text::Status);
    updateAction.choice.box = button(page, 200, 139, 110, 38, "", touchUpdate, nullptr, &updateAction.choice.caption);
    label(page, 13, 194, Text::UpdateHint, muted);
}
}

void createDashboard(bool live, const DisplaySettings& initial, UiActions callbacks) {
    liveMode = live;
    settings = initial;
    actions = callbacks;
    // The simulator shows an example address, since it has no network settings.
    if (!live) {
        lastState.connection = Connection::Online;
        strcpy(lastState.address, "192.0.2.10");
        strcpy(lastState.password, "01234567");
        lastState.hasKey = true;
    }
    auto* screen = lv_scr_act();
    lv_obj_remove_style_all(screen);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    createHome();
    createNetwork();
    createHotspot();
    createScreen();
    createOptions();
    createBoard();
    createUpdate();
    refresh();
    show(live ? Network : Home);
    lv_timer_create([](lv_timer_t*) {
        if (currentPage == Board) updateBoard();
        if (currentPage == Update) showUpdate();
    }, 1000, nullptr);
}

void updateDashboard(const LiveState& state) {
    lastState = state;
    const auto& reading = state.reading;
    if (reading.time[0]) {
        claude.update(reading.claude);
        codex.update(reading.codex);
        lv_label_set_text_fmt(timestamp, tr(Text::UpdatedAt), reading.time);
    } else {
        claude.clear();
        codex.clear();
        lv_label_set_text_static(timestamp, tr(Text::NoReading));
    }
    lv_label_set_text_static(status, connectionText(state.connection));
    lv_obj_set_style_text_color(status, lv_color_hex(state.connection == Connection::Online ? green : red), 0);
    updateNetwork();
    showUpdate();

    // The setup pages open at startup and close by themselves once the board is ready.
    const bool setup = currentPage == Network || currentPage == Hotspot;
    if (!state.address[0]) {
        if (state.hotspot[0] && !hotspotOffered) {
            hotspotOffered = true;
            if (setup) show(Hotspot);
        }
        return;
    }
    if (firstUpdate) {
        firstUpdate = false;
        waitingForApi = state.connection == Connection::NeedApi;
        if (setup) show(waitingForApi ? Network : Home);
    } else if (waitingForApi && state.connection == Connection::Online) {
        waitingForApi = false;
        if (setup) show(Home);
    }
}
