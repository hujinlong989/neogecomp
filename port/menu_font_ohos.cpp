// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogeocomp.
//
// The system's font for the in-game menu's Chinese (port/menu_font_ohos.h), by OH_Drawing: a font at the menu's size,
// the text a text blob of it, drawn white over a bitmap whose alpha is the mask the canvas' pixels get.
#include "menu_font_ohos.h"

#if defined(__OHOS__)

#include <native_drawing/drawing_bitmap.h>
#include <native_drawing/drawing_brush.h>
#include <native_drawing/drawing_canvas.h>
#include <native_drawing/drawing_error_code.h>
#include <native_drawing/drawing_font.h>
#include <native_drawing/drawing_rect.h>
#include <native_drawing/drawing_text_blob.h>
#include <native_drawing/drawing_text_declaration.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace port {

namespace {

// (the menu gives a capital's height; a font's capitals are about seven tenths of its size)
constexpr float kCapitals = 1.32f;
// (a capital's top above the baseline, of the font's size: what the menu's y is put at)
constexpr float kCapitalTop = 0.72f;
// (the smallest size the system's font draws Chinese at: the menu's small letters are a dot a pixel, which a smooth
// font has no shapes for)
constexpr float kLeastSize = 11.0f;

float FontSizeFor(float size) {
    return std::max(size * kCapitals, kLeastSize);
}

// The system's font at `size`; nullptr where it could not be made
OH_Drawing_Font *Lay(float size) {
    OH_Drawing_Font *font = OH_Drawing_FontCreate();
    if (!font) {
        return nullptr;
    }
    OH_Drawing_FontSetTextSize(font, size);
    return font;
}

// The text as one blob of that font (the blob's own size: what it is measured by, and drawn from); nullptr if none
OH_Drawing_TextBlob *Shaped(const char *text, size_t bytes, OH_Drawing_Font *font) {
    return OH_Drawing_TextBlobCreateFromText(text, bytes, font, TEXT_ENCODING_UTF8);
}

} // namespace

bool SystemMenuFont::Ready() const {
    OH_Drawing_Font *font = Lay(12.0f);
    if (!font) {
        return false;
    }
    OH_Drawing_FontDestroy(font);
    return true;
}

std::string SystemMenuFont::Key(const std::string &s, float size) {
    // (the size as its hundredths: a small integer, and not a float's text that may vary)
    char suffix[32];
    std::snprintf(suffix, sizeof suffix, "\x1f%ld", std::lround(static_cast<double>(size) * 100.0));
    return s + suffix;
}

float SystemMenuFont::Width(const char *s, float size) const {
    if (!s || !*s) {
        return 0.0f;
    }
    const std::string text = s;
    const std::string key = Key(text, size);
    std::lock_guard<std::mutex> hold(m_lock);
    const auto found = m_widths.find(key);
    if (found != m_widths.end()) {
        return found->second;
    }
    float width = 0.0f;
    if (OH_Drawing_Font *font = Lay(FontSizeFor(size))) {
        if (OH_Drawing_TextBlob *blob = Shaped(s, text.size(), font)) {
            OH_Drawing_Rect *bounds = OH_Drawing_RectCreate(0, 0, 0, 0);
            OH_Drawing_TextBlobGetBounds(blob, bounds);
            width = OH_Drawing_RectGetWidth(bounds);
            OH_Drawing_RectDestroy(bounds);
            OH_Drawing_TextBlobDestroy(blob);
        }
        OH_Drawing_FontDestroy(font);
    }
    m_widths[key] = width;
    return width;
}

const SystemMenuFont::Mask &SystemMenuFont::MaskOf(const std::string &s, float size) const {
    const std::string key = Key(s, size);
    const auto found = m_masks.find(key);
    if (found != m_masks.end()) {
        return found->second;
    }

    Mask mask;
    const float font = FontSizeFor(size);
    OH_Drawing_Font *face = Lay(font);
    if (!face) {
        return m_masks.emplace(key, std::move(mask)).first->second;
    }
    OH_Drawing_TextBlob *blob = Shaped(s.c_str(), s.size(), face);
    if (!blob) {
        OH_Drawing_FontDestroy(face);
        return m_masks.emplace(key, std::move(mask)).first->second;
    }
    OH_Drawing_Rect *bounds = OH_Drawing_RectCreate(0, 0, 0, 0);
    OH_Drawing_TextBlobGetBounds(blob, bounds);
    const float left = OH_Drawing_RectGetLeft(bounds), right = OH_Drawing_RectGetRight(bounds);
    const float above = OH_Drawing_RectGetTop(bounds), below = OH_Drawing_RectGetBottom(bounds);
    OH_Drawing_RectDestroy(bounds);

    // (room around the text, and the text's own box: what a capital's top, a Chinese character and a descender take)
    const int side = static_cast<int>(std::ceil(static_cast<double>(font) * 0.20)) + 2;
    const int width = static_cast<int>(std::ceil(static_cast<double>(right - left))) + 2 * side;
    const int height = static_cast<int>(std::ceil(static_cast<double>(below - above))) + 2 * side;

    mask.width = width;
    mask.height = height;
    mask.left = -side;
    // (the baseline's place in the bitmap is `side - above`; a capital's top is that much below it)
    const double baseline = static_cast<double>(side) - static_cast<double>(above);
    mask.top = -static_cast<int>(std::lround(baseline - static_cast<double>(kCapitalTop) * static_cast<double>(font)));

    OH_Drawing_Bitmap *bitmap = OH_Drawing_BitmapCreate();
    OH_Drawing_BitmapFormat format{COLOR_FORMAT_RGBA_8888, ALPHA_FORMAT_UNPREMUL};
    OH_Drawing_BitmapBuild(bitmap, static_cast<uint32_t>(width), static_cast<uint32_t>(height), &format);
    OH_Drawing_Canvas *canvas = OH_Drawing_CanvasCreate();
    OH_Drawing_CanvasBind(canvas, bitmap);
    OH_Drawing_CanvasClear(canvas, 0x00000000u);
    OH_Drawing_Brush *brush = OH_Drawing_BrushCreate();
    OH_Drawing_BrushSetAntiAlias(brush, true);
    OH_Drawing_BrushSetColor(brush, 0xFFFFFFFFu);
    OH_Drawing_CanvasAttachBrush(canvas, brush);
    OH_Drawing_CanvasDrawTextBlob(canvas, blob, static_cast<float>(side) - left, static_cast<float>(baseline));
    OH_Drawing_CanvasDetachBrush(canvas);

    const uint8_t *pixels = static_cast<const uint8_t *>(OH_Drawing_BitmapGetPixels(bitmap));
    mask.alpha.resize(static_cast<size_t>(width) * static_cast<size_t>(height));
    if (pixels) {
        for (size_t i = 0, n = mask.alpha.size(); i < n; i++) {
            mask.alpha[i] = pixels[i * 4 + 3]; // (RGBA: its alpha)
        }
    } else {
        std::fill(mask.alpha.begin(), mask.alpha.end(), 0);
    }

    OH_Drawing_BrushDestroy(brush);
    OH_Drawing_CanvasDestroy(canvas);
    OH_Drawing_BitmapDestroy(bitmap);
    OH_Drawing_TextBlobDestroy(blob);
    OH_Drawing_FontDestroy(face);
    return m_masks.emplace(key, std::move(mask)).first->second;
}

void SystemMenuFont::Draw(uint32_t *pixels, int width, int height, float x, float y, float size, uint32_t color,
                          const char *s) const {
    if (!pixels || !s || !*s || width <= 0 || height <= 0) {
        return;
    }
    std::lock_guard<std::mutex> hold(m_lock);
    const Mask &mask = MaskOf(s, size);
    if (mask.width <= 0 || mask.height <= 0) {
        return;
    }
    const int left = static_cast<int>(std::lround(x)) + mask.left;
    const int top = static_cast<int>(std::lround(y)) + mask.top;
    const uint32_t given = (color >> 24) & 0xFFu;
    const uint32_t red = color & 0xFFu, green = (color >> 8) & 0xFFu, blue = (color >> 16) & 0xFFu;
    for (int py = 0; py < mask.height; py++) {
        const int at = top + py;
        if (at < 0 || at >= height) {
            continue;
        }
        for (int px = 0; px < mask.width; px++) {
            const int x0 = left + px;
            if (x0 < 0 || x0 >= width) {
                continue;
            }
            const uint32_t alpha =
                mask.alpha[static_cast<size_t>(py) * static_cast<size_t>(mask.width) + px] * given / 255u;
            if (!alpha) {
                continue;
            }
            const size_t place = static_cast<size_t>(at) * static_cast<size_t>(width) + x0;
            const uint32_t under = pixels[place];
            const uint32_t inv = 255u - alpha;
            const uint32_t r = (red * alpha + (under & 0xFFu) * inv) / 255u;
            const uint32_t g = (green * alpha + ((under >> 8) & 0xFFu) * inv) / 255u;
            const uint32_t b = (blue * alpha + ((under >> 16) & 0xFFu) * inv) / 255u;
            pixels[place] = 0xFF000000u | (b << 16) | (g << 8) | r;
        }
    }
}

} // namespace port

#endif
