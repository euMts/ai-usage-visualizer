// Linux counterpart of retina.cpp. It draws the same shapes and fonts with stb.
#include "retina.h"
#include "ui/fonts.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include <stb_truetype.h>

namespace {
struct Font {
    std::vector<unsigned char> data;
    stbtt_fontinfo info{};
};

std::vector<uint32_t> canvas;  // ARGB8888, always opaque.
int canvasWidth = 0;
int canvasHeight = 0;
SDL_Texture* texture;
Font text, symbols;

void blend(int x, int y, uint32_t color, int alpha) {
    if (x < 0 || y < 0 || x >= canvasWidth || y >= canvasHeight || alpha <= 0) return;
    auto& pixel = canvas[size_t(y) * canvasWidth + x];
    uint32_t mixed = 0xFF;
    for (int shift = 16; shift >= 0; shift -= 8) {
        const int from = (pixel >> shift) & 255;
        const int to = (color >> shift) & 255;
        mixed = mixed << 8 | uint32_t((from * (255 - alpha) + to * alpha + 127) / 255);
    }
    pixel = mixed;
}

// The edges use the distance to the shape, which gives about one pixel of smoothing.
void fillRounded(double left, double top, double right, double bottom, double radius,
                 lv_color_t color, lv_opa_t opacity) {
    const auto rgb = lv_color_to32(color);
    const double centerX = (left + right) / 2, centerY = (top + bottom) / 2;
    const double innerX = (right - left) / 2 - radius, innerY = (bottom - top) / 2 - radius;
    const int firstX = std::max(0, int(std::floor(left))), lastX = std::min(canvasWidth, int(std::ceil(right)));
    const int firstY = std::max(0, int(std::floor(top))), lastY = std::min(canvasHeight, int(std::ceil(bottom)));
    for (int y = firstY; y < lastY; ++y) {
        const double dy = std::abs(y + 0.5 - centerY) - innerY;
        for (int x = firstX; x < lastX; ++x) {
            const double dx = std::abs(x + 0.5 - centerX) - innerX;
            const double distance = std::hypot(std::max(dx, 0.0), std::max(dy, 0.0))
                + std::min(std::max(dx, dy), 0.0) - radius;
            blend(x, y, rgb, int(std::lround(std::clamp(0.5 - distance, 0.0, 1.0) * opacity)));
        }
    }
}

void drawRect(lv_draw_ctx_t*, const lv_draw_rect_dsc_t* style, const lv_area_t* area) {
    if (!style->bg_opa) return;
    double left = area->x1;
    double right = area->x2 + 1;
    // LVGL clips the bar indicator with a mask. The center row gives the
    // horizontal limits used to redraw the ends at high resolution.
    if (lv_draw_mask_get_cnt()) {
        lv_opa_t row[width];
        const int length = lv_area_get_width(area);
        if (length > width) return;
        std::fill_n(row, length, LV_OPA_COVER);
        const auto result = lv_draw_mask_apply(row, area->x1, (area->y1 + area->y2) / 2, length);
        if (result == LV_DRAW_MASK_RES_TRANSP) return;
        int start = 0;
        int end = length;
        while (start < end && !row[start]) ++start;
        while (end > start && !row[end - 1]) --end;
        if (start == end) return;
        right = left + end;
        left += start;
    }
    const double scale = double(canvasWidth) / width;
    const double radius = std::min<double>(style->radius, std::min<double>(right - left, lv_area_get_height(area)) / 2);
    fillRounded(left * scale, area->y1 * scale, right * scale, (area->y2 + 1) * scale, radius * scale,
                style->bg_color, style->bg_opa);
}

void drawLetter(lv_draw_ctx_t*, const lv_draw_label_dsc_t* style, const lv_point_t* pos,
                uint32_t letter) {
    const Font* font = &text;
    double size = style->font == titleFont() ? 18 : 16;
    // Montserrat has no refresh icon. DejaVu Sans, also bundled with LVGL, has a circular arrow.
    if (letter == 0xF021) {
        font = &symbols;
        size = 18;
        letter = 0x21BB;
    }
    const int glyph = stbtt_FindGlyphIndex(&font->info, int(letter));
    if (!glyph) return;
    const double scale = double(canvasWidth) / width;
    const float fontScale = stbtt_ScaleForMappingEmToPixels(&font->info, float(size * scale));
    const double x = pos->x * scale;
    const double baseline = (pos->y + style->font->line_height - style->font->base_line) * scale;
    const int originX = int(std::floor(x)), originY = int(std::floor(baseline));
    int w, h, offsetX, offsetY;
    auto* bitmap = stbtt_GetGlyphBitmapSubpixel(&font->info, fontScale, fontScale, float(x - originX),
        float(baseline - originY), glyph, &w, &h, &offsetX, &offsetY);
    if (!bitmap) return;  // A space has no shape.
    const auto rgb = lv_color_to32(style->color);
    for (int row = 0; row < h; ++row) {
        for (int column = 0; column < w; ++column) {
            blend(originX + offsetX + column, originY + offsetY + row, rgb, bitmap[row * w + column] * style->opa / 255);
        }
    }
    stbtt_FreeBitmap(bitmap, nullptr);
}

void initDraw(lv_disp_drv_t*, lv_draw_ctx_t* context) {
    *context = {};
    context->draw_rect = drawRect;
    context->draw_letter = drawLetter;
}

bool load(Font& font, const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    font.data.assign(std::istreambuf_iterator<char>(file), {});
    if (!font.data.empty() && stbtt_InitFont(&font.info, font.data.data(), 0)) return true;
    SDL_SetError("%s", path.c_str());
    return false;
}
}

bool loadFont() {
    auto* base = SDL_GetBasePath();
    if (!base) return false;
    const std::string folder = base;
    SDL_free(base);
    return load(text, folder + "Montserrat-Medium.ttf") && load(symbols, folder + "DejaVuSans.ttf");
}

void configureRetina(lv_disp_drv_t* driver) {
    driver->draw_ctx_size = sizeof(lv_draw_ctx_t);
    driver->draw_ctx_init = initDraw;
    driver->full_refresh = 1;
    // The canvas keeps the physical buffer. LVGL only needs a logical one.
    static lv_color_t logical[width * height];
    static lv_disp_draw_buf_t buffer;
    lv_disp_draw_buf_init(&buffer, logical, nullptr, width * height);
    driver->draw_buf = &buffer;
}

bool resizeCanvas(SDL_Renderer* renderer) {
    int w, h;
    if (SDL_GetRendererOutputSize(renderer, &w, &h) != 0) return false;
    const int units = std::min(w / 4, h / 3);
    if (units <= 0) return false;
    w = units * 4;
    h = units * 3;
    if (texture && canvasWidth == w && canvasHeight == h) return true;
    auto* target = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, w, h);
    if (!target) return false;
    if (texture) SDL_DestroyTexture(texture);
    texture = target;
    canvasWidth = w;
    canvasHeight = h;
    canvas.assign(size_t(w) * h, 0xFF000000);
    if (lv_disp_get_default()) lv_obj_invalidate(lv_scr_act());
    return true;
}

void presentCanvas(SDL_Renderer* renderer, int brightness) {
    const Uint8 tint = brightness * 255 / 100;
    SDL_SetTextureColorMod(texture, tint, tint, tint);
    SDL_UpdateTexture(texture, nullptr, canvas.data(), canvasWidth * int(sizeof(uint32_t)));
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, texture, nullptr, nullptr);
    SDL_RenderPresent(renderer);
}

void releaseCanvas() {
    SDL_DestroyTexture(texture);
    texture = nullptr;
}
