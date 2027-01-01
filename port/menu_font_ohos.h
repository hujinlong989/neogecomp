// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogeocomp.
//
// HarmonyOS: the in-game menu's text in the system's own font, which has the Chinese the dot font has not
// (recomp-common/text.h draws ASCII, Latin-1 and Hangul). A recomp::MenuFont (recomp-common/menu.h): Width measures,
// Draw rasterizes the text with OH_Drawing (a text blob over a bitmap, drawing_text_blob.h) and blends it into the
// menu's canvas, its masks kept for as long as the menu runs. The menu is given it when the language is Chinese
// (port/main.cpp); every other language keeps the dot font.
#pragma once

#if defined(__OHOS__)

#include "../recomp-common/menu.h"

#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace port {

class SystemMenuFont : public recomp::MenuFont {
public:
    SystemMenuFont() = default;
    ~SystemMenuFont() override = default;
    // False where the system's text could not be set up: the menu then keeps its dot font
    bool Ready() const;
    // `size`: a capital's height, in the menu's pixels
    float Width(const char *s, float size) const override;
    void Draw(uint32_t *pixels, int width, int height, float x, float y, float size, uint32_t color,
              const char *s) const override;

private:
    struct Mask {
        int width = 0, height = 0; // (the mask's own, in pixels)
        int left = 0, top = 0;     // (where its top left corner goes, from the text's x and the capitals' top)
        std::vector<uint8_t> alpha;
    };
    const Mask &MaskOf(const std::string &s, float size) const;
    static std::string Key(const std::string &s, float size);

    mutable std::mutex m_lock;
    mutable std::unordered_map<std::string, Mask> m_masks;
    mutable std::unordered_map<std::string, float> m_widths;
};

} // namespace port

#endif
