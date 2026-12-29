#include "retina.h"
#include "ui/fonts.h"
#include <CoreGraphics/CoreGraphics.h>
#include <CoreText/CoreText.h>
#include <algorithm>
#include <string>

namespace {
CGContextRef canvas;
SDL_Texture* texture;
CTFontRef regular, large, symbols;

void setColor(lv_color_t color, lv_opa_t opacity) {
    const auto rgb = lv_color_to32(color);
    CGContextSetRGBFillColor(canvas, ((rgb >> 16) & 255) / 255.0,
                             ((rgb >> 8) & 255) / 255.0, (rgb & 255) / 255.0,
                             opacity / 255.0);
}

void drawRect(lv_draw_ctx_t*, const lv_draw_rect_dsc_t* style, const lv_area_t* area) {
    if (!style->bg_opa) return;
    auto bounds = CGRectMake(area->x1, height - area->y2 - 1,
                             lv_area_get_width(area), lv_area_get_height(area));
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
        bounds.origin.x += start;
        bounds.size.width = end - start;
    }
    setColor(style->bg_color, style->bg_opa);
    const auto radius = std::min<double>(style->radius, std::min(bounds.size.width, bounds.size.height) / 2);
    if (!radius) {
        CGContextFillRect(canvas, bounds);
        return;
    }
    auto path = CGPathCreateWithRoundedRect(bounds, radius, radius, nullptr);
    CGContextAddPath(canvas, path);
    CGContextFillPath(canvas);
    CGPathRelease(path);
}

void drawLetter(lv_draw_ctx_t*, const lv_draw_label_dsc_t* style, const lv_point_t* pos,
                uint32_t letter) {
    auto font = style->font == titleFont() ? large : regular;
    // LVGL's refresh icon maps to the circular arrow in Apple Symbols.
    if (letter == 0xF021) {
        font = symbols;
        letter = 0x21BB;
    }
    const UniChar character = letter;
    CGGlyph glyph;
    if (!CTFontGetGlyphsForCharacters(font, &character, &glyph, 1)) return;
    setColor(style->color, style->opa);
    const auto baseline = height - pos->y - style->font->line_height + style->font->base_line;
    const auto point = CGPointMake(pos->x, baseline);
    CTFontDrawGlyphs(font, &glyph, &point, 1, canvas);
}

void initDraw(lv_disp_drv_t*, lv_draw_ctx_t* context) {
    *context = {};
    context->draw_rect = drawRect;
    context->draw_letter = drawLetter;
}
}

bool loadFont() {
    auto* base = SDL_GetBasePath();
    if (!base) return false;
    const std::string path = std::string(base) + "Montserrat-Medium.ttf";
    SDL_free(base);
    auto url = CFURLCreateFromFileSystemRepresentation(nullptr,
        reinterpret_cast<const UInt8*>(path.data()), path.size(), false);
    auto provider = CGDataProviderCreateWithURL(url);
    CFRelease(url);
    if (!provider) return false;
    auto font = CGFontCreateWithDataProvider(provider);
    CGDataProviderRelease(provider);
    if (!font) return false;
    regular = CTFontCreateWithGraphicsFont(font, 16, nullptr, nullptr);
    large = CTFontCreateWithGraphicsFont(font, 18, nullptr, nullptr);
    CGFontRelease(font);
    symbols = CTFontCreateWithName(CFSTR("Apple Symbols"), 18, nullptr);
    return regular && large && symbols;
}

void configureRetina(lv_disp_drv_t* driver) {
    driver->draw_ctx_size = sizeof(lv_draw_ctx_t);
    driver->draw_ctx_init = initDraw;
    driver->full_refresh = 1;
    // Core Graphics keeps the physical buffer. LVGL only needs a logical one.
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
    if (canvas && CGBitmapContextGetWidth(canvas) == w && CGBitmapContextGetHeight(canvas) == h) {
        return true;
    }
    auto space = CGColorSpaceCreateDeviceRGB();
    auto next = CGBitmapContextCreate(nullptr, w, h, 8, w * 4, space,
                                     kCGBitmapByteOrder32Little | kCGImageAlphaPremultipliedFirst);
    CGColorSpaceRelease(space);
    if (!next) return false;
    auto target = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, w, h);
    if (!target) {
        CGContextRelease(next);
        return false;
    }
    CGContextRelease(canvas);
    SDL_DestroyTexture(texture);
    canvas = next;
    texture = target;
    CGContextScaleCTM(canvas, double(w) / width, double(h) / height);
    if (lv_disp_get_default()) lv_obj_invalidate(lv_scr_act());
    return true;
}

void presentCanvas(SDL_Renderer* renderer, int brightness) {
    const Uint8 tint = brightness * 255 / 100;
    SDL_SetTextureColorMod(texture, tint, tint, tint);
    SDL_UpdateTexture(texture, nullptr, CGBitmapContextGetData(canvas), CGBitmapContextGetBytesPerRow(canvas));
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, texture, nullptr, nullptr);
    SDL_RenderPresent(renderer);
}

void releaseCanvas() {
    CGContextRelease(canvas);
    SDL_DestroyTexture(texture);
    CFRelease(regular);
    CFRelease(large);
    CFRelease(symbols);
}
