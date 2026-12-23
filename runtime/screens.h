// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Widescreen for ADK's action games, whose planes are made of screens (Magician Lord, Ninja Combat, Blue's Journey; the
// fighting games' own, with other runs and their cameras' limits, are in adk_wide.h): a plane is 21 sprites side by
// side, 336 pixels round, and its scenery is screens of 16 by 16 tiles, each naming the ones beside, above and below it.
// The columns past the board's edges are made here from the same screens. The picture only.
#pragma once

#include "ring.h"

namespace neogecomp::screens {

constexpr int kSprites = 21, kQuarter = 64;
constexpr uint16_t kBlank = 0x20;

// The run of one tile over and over: a blank one's, or one marked in its attributes (both animation bits, which it then has not)
enum class Same { Blank, Marked };

// Where a plane's fields are in the work RAM, from its block's beginning; plane n's are 4 n bytes after the first's
constexpr uint32_t kUp = 0x20B, kAcross = 0x217;               // (u8) where the picture is in the screen, from its foot and left
constexpr uint32_t kQuarters = 0x238;                          // (u32) four addresses a screen: upper left, lower left, upper right, lower right
constexpr uint32_t kScreen = 0x244, kFirst = 0x246;            // (u16) the screen at the picture's left edge, the first sprite
constexpr uint32_t kAbove = 0x250, kBelow = 0x25C, kRight = 0x268, kLeft = 0x274; // (u32) a word a screen, 0 = none

// A quarter of a screen, 8 by 8 tiles, unpacked: a run is a byte (its kind in bits 6-7, how many more tiles in the rest), the
// first's two words, and for each tile more the bytes that change
inline void Unpack(const Board &b, uint32_t at, Same rule, uint16_t (&words)[kQuarter * 2]) {
    const auto byte = [&](uint32_t a) -> uint32_t { return a < b.program.size() ? b.program[a] : 0; };
    int tile = 0;
    while (tile < kQuarter) {
        const uint32_t kind = byte(at) >> 6, more = byte(at) & 63;
        uint32_t attributes = byte(at + 1) << 8 | byte(at + 2), number = byte(at + 3) << 8 | byte(at + 4);
        const bool same = kind == 0 && more != 0 && (rule == Same::Blank ? number == kBlank : (attributes & 12) == 12);
        if (same && rule == Same::Marked) {
            attributes &= 0xFFF3;
        }
        at += 5;
        for (uint32_t i = 0;; i++) {
            words[tile * 2] = static_cast<uint16_t>(number);
            words[tile * 2 + 1] = static_cast<uint16_t>(attributes);
            if (++tile == kQuarter || i == more) {
                break;
            }
            if (same) {
                continue;
            }
            if (kind == 0) {
                attributes = (attributes & 0xFF00) | byte(at++);
            } else if (kind == 1) {
                attributes = (attributes & 0x00FF) | byte(at++) << 8;
            } else if (kind == 3) {
                attributes = byte(at) << 8 | byte(at + 1);
                at += 2;
            }
            number = (number & 0xFF00) | byte(at++);
        }
    }
}

// Plane `n` of the block at `block`: its columns past those its sprites have
inline void Add(Board &b, uint32_t block, int n, Same rule) {
    auto &video = b.video;
    const uint16_t *vram = video.s.vram;
    const uint32_t plane = block + static_cast<uint32_t>(n) * 4;
    const auto byte = [&](uint32_t at) { return static_cast<int>(b.ram[at & 0xFFFF]); };
    const auto word = [&](uint32_t at) { return static_cast<uint32_t>(byte(at) << 8 | byte(at + 1)); };
    const auto address = [&](uint32_t at) { return word(at) << 16 | word(at + 2); };
    const auto beside = [&](uint32_t table, uint32_t screen) { return screen == 0 ? 0u : ring::RomWord(b, address(plane + table) + screen * 2); };
    const int first = static_cast<int>(word(plane + kFirst)), across = byte(plane + kAcross);
    const uint32_t here = word(plane + kScreen);
    if (first < 1 || first + kSprites > 381 || here == 0) {
        return;
    }
    // where the sprites are: a chain's first has its place, the others follow
    int at[kSprites], x = 0, tallest = 0, height = 0, y = 0;
    bool shown[kSprites];
    for (int i = 0; i < kSprites; i++) {
        const uint16_t tall = vram[0x8200 + first + i];
        if (!(tall & 64)) {
            tallest = tall & 63;
            x = vram[0x8400 + first + i] >> 7;
            if (tallest > height) {
                height = tallest;
                y = (0x200 - (tall >> 7)) & 511;
            }
        } else {
            x += 16;
        }
        at[i] = x & 511;
        shown[i] = tallest != 0;
    }
    if (height == 0) {
        return;
    }
    // the picture's top row in its screen; its foot being on a screen's last line there is one row less, all in this screen
    const int up = byte(plane + kUp) + 0xE0, inScreen = up == 0x100 ? 0 : (~up & 0xFF) >> 4;
    uint32_t unpackedFrom = 0;
    uint16_t quarter[kQuarter * 2];
    // the 16 rows from there of the column `column` (from the first of `here`), false where there is no scenery
    const auto read = [&](int column, uint16_t (&out)[32]) {
        uint32_t screen = here;
        for (int i = column >> 4; i < 0; i++) {
            screen = beside(kLeft, screen);
        }
        for (int i = column >> 4; i > 0; i--) {
            screen = beside(kRight, screen);
        }
        if (screen == 0) {
            return false;
        }
        if (up > 0x100) {
            const uint32_t above = beside(kAbove, screen);
            screen = above != 0 ? above : screen;
        }
        for (int i = 0; i < 16; i++) {
            const int row = inScreen + i;
            const uint32_t from = row < 16 ? screen : beside(kBelow, screen);
            out[i * 2] = kBlank;
            out[i * 2 + 1] = 0;
            if (from == 0) {
                continue;
            }
            const uint32_t at = ring::RomLong(b, address(plane + kQuarters) + from * 16 + ((row & 8) ? 4 : 0) + ((column & 8) ? 8 : 0));
            if (at != unpackedFrom) {
                Unpack(b, at, rule, quarter);
                unpackedFrom = at;
            }
            const int tile = (row & 7) * 8 + (column & 7);
            out[i * 2] = quarter[tile * 2];
            out[i * 2 + 1] = quarter[tile * 2 + 1];
        }
        return true;
    };
    // The row of video memory that one is in: the stages begin their planes in their own places, so it is where the columns
    // the board shows are as the map has them
    // (and as far across as they are: the work RAM may be a frame ahead of them)
    uint16_t words[32];
    int like[32] = {}, seen = 0, lag = 0;
    for (int i = 0; i < kSprites; i++) {
        const int left = at[i] >= 416 ? at[i] - 512 : at[i];
        if (!shown[i] || left <= -16 || left >= NeoVideo::kWidth || !read((left + across + 8) >> 4, words)) {
            continue;
        }
        lag = left - (((left + across + 8) >> 4) * 16 - across);
        for (int row = 0; row < 14; row++) {
            if (words[row * 2] == kBlank) {
                continue;
            }
            seen++;
            for (int top = 0; top < 32; top++) {
                like[top] += vram[(first + i) * 64 + ((top + row) & 31) * 2] == words[row * 2];
            }
        }
    }
    const int top = static_cast<int>(std::max_element(like, like + 32) - like);
    if (like[top] * 2 < seen || seen == 0) {
        return; // (the plane does not show its screens now)
    }
    for (int column = (across - 96) >> 4; column * 16 - across < 416; column++) {
        const int left = column * 16 - across + lag;
        int there = 0;
        while (there < kSprites && !(shown[there] && std::abs(((at[there] - left + 256) & 511) - 256) < 8)) {
            there++;
        }
        const bool inPicture = left > -16 && left < NeoVideo::kWidth;
        if ((there < kSprites && inPicture) || !read(column, words)) {
            continue;
        }
        if (there < kSprites) {
            // (a sprite waiting beside the picture may not have its tiles yet)
            NeoVideo::PlacedColumn waiting{};
            waiting.sprite = first + there;
            waiting.x = left;
            waiting.given = true;
            std::copy_n(&vram[waiting.sprite * 64], 64, waiting.words);
            for (int row = 0; row < 16; row++) {
                std::copy_n(&words[row * 2], 2, &waiting.words[((top + row) & 31) * 2]);
            }
            video.placed.push_back(waiting);
            continue;
        }
        NeoVideo::StageColumn made{};
        made.sprite = first + ((column % kSprites) + kSprites) % kSprites;
        made.x = left;
        made.y = y;
        made.rows = std::min(height, 32);
        for (int row = 0; row < 32; row++) {
            made.words[row * 2] = kBlank;
        }
        for (int row = 0; row < 16; row++) {
            std::copy_n(&words[row * 2], 2, &made.words[((top + row) & 31) * 2]);
        }
        video.columns.push_back(made);
    }
}

// Every plane of the block at `block`, for Facts::scenery's NeoVideo::beforeScene; `least` as NeoVideo::SettledView has it
inline void Place(Board &b, uint32_t block, int planes, Same rule = Same::Blank, int least = 60) {
    b.video.columns.clear();
    b.video.placed.clear();
    b.video.viewLeft = b.video.SettledView(least);
    for (int n = 0; n < planes; n++) {
        Add(b, block, n, rule);
    }
    ring::Sort(b);
}

} // namespace neogecomp::screens
