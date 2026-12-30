#include "retina.h"
#include "i18n/text.h"
#include "ui/dashboard.h"
#include <SDL.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
lv_indev_data_t mouse{};
lv_timer_t* inputTimer;
bool dirty = false;

void useSystemLanguage() {
    auto* locales = SDL_GetPreferredLocales();
    if (locales && locales->language && std::strcmp(locales->language, "pt") == 0) {
        setLanguage(Language::Portuguese);
    }
    SDL_free(locales);
}

void fitWindow(SDL_Window* window) {
    const int display = SDL_GetWindowDisplayIndex(window);
    SDL_Rect usable;
    if (display < 0 || SDL_GetDisplayUsableBounds(display, &usable) != 0) return;

    int top, left, bottom, right;
    if (SDL_GetWindowBordersSize(window, &top, &left, &bottom, &right) != 0) {
        // Reserve room for the title bar when SDL does not report the borders.
        top = 32;
        left = bottom = right = 0;
    }
    const int availableWidth = usable.w - left - right;
    const int availableHeight = usable.h - top - bottom;
    // Each unit is a block of 4 × 3 window points.
    const int units = std::min(availableWidth / 4, availableHeight / 3);
    if (units <= 0) return;
    const int windowWidth = units * 4;
    const int windowHeight = units * 3;
    SDL_SetWindowSize(window, windowWidth, windowHeight);
    SDL_SetWindowPosition(window, usable.x + left + (availableWidth - windowWidth) / 2,
                          usable.y + top + (availableHeight - windowHeight) / 2);
}

void flush(lv_disp_drv_t* driver, const lv_area_t*, lv_color_t*) {
    dirty = true;
    lv_disp_flush_ready(driver);
}

void readMouse(lv_indev_drv_t*, lv_indev_data_t* data) {
    *data = mouse;
}

void saveSettings(const DisplaySettings& settings) {
    screenPower().configure(settings, lv_tick_get());
}

void restart() {}

BoardStatus boardStatus() {
    return {SDL_GetTicks() / 1000, 150 * 1024};
}

void handleEvent(const SDL_Event& event) {
    if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_EXPOSED) {
        dirty = true;
    }
    if (event.type == SDL_MOUSEMOTION) {
        mouse.point.x = event.motion.x;
        mouse.point.y = event.motion.y;
    }
    if ((event.type == SDL_MOUSEBUTTONDOWN || event.type == SDL_MOUSEBUTTONUP)
        && event.button.button == SDL_BUTTON_LEFT) {
        mouse.point.x = event.button.x;
        mouse.point.y = event.button.y;
        mouse.state = event.type == SDL_MOUSEBUTTONDOWN ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
        lv_indev_read_timer_cb(inputTimer);
    }
}
}

int main(int argc, char** argv) {
    useSystemLanguage();
    const bool automatic = argc == 1 || std::strcmp(argv[1], "auto") == 0;
    const int scale = automatic ? 1 : std::atoi(argv[1]);
    if (scale < 1 || scale > 5) {
        std::fprintf(stderr, "%s\n", tr(Text::InvalidScale));
        return 1;
    }
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::fprintf(stderr, "%s\n", SDL_GetError());
        return 1;
    }
    auto* window = SDL_CreateWindow("AI Usage Visualizer", SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED, width * scale, height * scale,
        SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (window && automatic) fitWindow(window);
    auto* renderer = window ? SDL_CreateRenderer(window, -1, 0) : nullptr;
    if (!renderer || SDL_RenderSetLogicalSize(renderer, width, height) != 0 ||
        !loadFont() || !resizeCanvas(renderer)) {
        std::fprintf(stderr, "%s: %s\n", tr(Text::SimulatorError), SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_SetWindowMinimumSize(window, width, height);
    inputTimer = setupDisplay(flush, readMouse, configureRetina);
    screenPower().configure({}, lv_tick_get());
    createDashboard(false, screenPower().current(), {saveSettings, nullptr, nullptr, restart, boardStatus});
    SDL_ShowWindow(window);
    Uint32 last = SDL_GetTicks();
    bool running = true;
    int brightness = -1;
    while (running) {
        SDL_Event event;
        bool resized = false;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
            if (event.type == SDL_WINDOWEVENT &&
                (event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
                 event.window.event == SDL_WINDOWEVENT_DISPLAY_CHANGED)) {
                resized = true;
            }
            handleEvent(event);
        }
        if (resized) {
            resizeCanvas(renderer);
            dirty = true;
        }
        const Uint32 now = SDL_GetTicks();
        lv_tick_inc(now - last);
        last = now;
        screenPower().tick(lv_tick_get());
        lv_timer_handler();
        if (brightness != screenPower().level()) {
            brightness = screenPower().level();
            dirty = true;
        }
        if (dirty) {
            presentCanvas(renderer, brightness);
            dirty = false;
        }
        SDL_Delay(8);
    }
    releaseCanvas();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
