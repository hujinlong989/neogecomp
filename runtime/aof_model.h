// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
//
// The model viewer (runtime/model.h) of Art of Fighting 1 and 2, on one engine: how it keeps an animation, read from the
// games' own programs (Art of Fighting 2's stepped at 004A00, Art of Fighting's at 003D7C). A game gives an AofModel, its
// own addresses. Art of Fighting 3 is another engine.
//
// What is drawn is a piece, a block of 100 in work RAM (player 1's from 109000 on): an animation's number, the frame of it
// shown, the time that has left and how fast it goes (its top bit: held), and the flags of the frame (bit 7: the
// animation is over). The table whose address is at FC has a long for each number: how many frames, and where they are, 4
// bytes each: the time (0, or 80 in Art of Fighting 2, for good), the flags and where its picture and boxes are. A fighter is
// a block of its own, whose state's routine changes the animation of its body, the piece at 109000 (10A000 player 2's).
#pragma once

#include "fight.h"
#include "model.h"

#include <vector>

namespace neogecomp::fight {

struct AofModel {
    // In a piece
    uint32_t number = 0, time = 0, speed = 0, frame = 0, flags = 0, facing = 0, request = 0, moves = 0;
    uint32_t x = 0, height = 0, speeds = 0;
    // (a frame's time and speed: 256 to a frame of the game, or 1)
    bool fine = false;
    // In a fighter: its state, and where it looks for the flags of its body's frame (0: at the body)
    uint32_t state = 0, over = 0;
    // The state that does nothing, and the one that waits for an animation to be over to stand
    uint8_t still = 0, waits = 0;
    // The pieces that are a fighter's shadow and the box that pushes the other (its last), the routine's number of a shadow
    // and that of nothing; and a piece's box: whether it is on, and its top, the bottom after it
    uint32_t shadow = 0, push = 0x800, boxOn = 0, boxTop = 0;
    uint16_t shadowDrawn = 0, nothing = 0;
    uint32_t cameraX = 0;
    // The other pieces, and the routines' numbers of those that an animation throws (a shot, a cloth taken off): each ends as
    // the game ends it, its number 0, when another animation is shown
    uint32_t others = 0x10B000, otherCount = 64;
    std::vector<uint16_t> thrown;
    // The numbers of a character's animations: the first, and how many
    uint32_t (*first)(int character) = nullptr;
    int (*count)(int character) = nullptr;
};

namespace aof_model {
    constexpr uint32_t kFighter = 0x109280, kPieces = 0x109000, kSide = 0x100, kPlayer2 = 0x1000;
    constexpr int kFrames = 0x80;

    inline AofModel &TheAofModel() {
        static AofModel m;
        return m;
    }
    inline uint32_t ProgramLong(const Board &b, uint32_t at) {
        return at + 4 <= b.program.size() ? static_cast<uint32_t>(b.program[at]) << 24 | static_cast<uint32_t>(b.program[at + 1]) << 16 |
                                                static_cast<uint32_t>(b.program[at + 2]) << 8 | b.program[at + 3]
                                          : 0;
    }
    inline void SetLong(Board &b, uint32_t address, uint32_t value) {
        SetWord(b, address, static_cast<uint16_t>(value >> 16));
        SetWord(b, address + 2, static_cast<uint16_t>(value));
    }
    // (a frame: 1000000, the animation's number, and which of its frames)
    inline uint32_t NumberOf(uint32_t frame) {
        return frame >> 8 & 0xFFFF;
    }
    inline uint32_t FramesOf(const Board &b, uint32_t number) {
        return ProgramLong(b, ProgramLong(b, 0xFC) + 4 * number);
    }
    inline uint32_t AnimationOf(const Board &b, int character, int, int index) {
        const AofModel &m = TheAofModel();
        if (index >= m.count(character)) {
            return 0;
        }
        const uint32_t number = m.first(character) + static_cast<uint32_t>(index), frames = FramesOf(b, number);
        const uint32_t count = frames >> 24, at = frames & 0xFFFFFF;
        if (!count || count > static_cast<uint32_t>(kFrames) || at + 4 * count > b.program.size()) {
            return 0;
        }
        // (several numbers are the same one: shown once)
        for (uint32_t before = m.first(character); before < number; before++) {
            if (FramesOf(b, before) == frames) {
                return 0;
            }
        }
        return 0x1000000 | number << 8;
    }
    inline uint32_t RecordOf(const Board &b, uint32_t frame) {
        return ProgramLong(b, (FramesOf(b, NumberOf(frame)) & 0xFFFFFF) + 4 * (frame & 0xFF));
    }
    inline int TimeOf(const Board &b, int, uint32_t frame) {
        const int time = static_cast<int>(RecordOf(b, frame) >> 24) & (TheAofModel().fine ? 0x7F : 0xFF);
        return time ? time : 8;
    }
    inline uint32_t AfterFrame(const Board &b, int, uint32_t frame) {
        const uint32_t record = RecordOf(b, frame), count = FramesOf(b, NumberOf(frame)) >> 24;
        if (!(record >> 24 & (TheAofModel().fine ? 0x7F : 0xFF)) || (record & 0x800000)) {
            return 0;
        }
        return (frame & 0xFF) + 1 < count ? frame + 1 : frame & ~0xFFu;
    }

    // What a frame does beside its picture (moving the fighter, throwing something) not done
    inline void Quiet(Board &b, uint32_t pieces) {
        const AofModel &m = TheAofModel();
        for (uint32_t n = 0; n < 8; n++) {
            SetByte(b, pieces + kSide * n + m.moves, 0);
        }
    }
    // A fighter where it is, on the ground, and moving nowhere
    inline void Still(Board &b, uint32_t fighter, uint32_t body) {
        const AofModel &m = TheAofModel();
        for (const uint32_t at : {fighter, body}) {
            SetLong(b, at + m.height, 0);
            for (uint32_t n = 0; n < 12; n += 4) {
                SetLong(b, at + m.speeds + n, 0);
            }
        }
        SetByte(b, fighter + m.state, m.still);
        SetByte(b, fighter + m.state + 1, 0);
        Quiet(b, body);
    }

    inline void EndThrown(Board &b) {
        const AofModel &m = TheAofModel();
        for (uint32_t n = 0; n < m.otherCount; n++) {
            const uint32_t at = m.others + kSide * n;
            for (const uint16_t routine : m.thrown) {
                if (static_cast<uint16_t>(Word(b, at)) == routine) {
                    SetWord(b, at, 0);
                }
            }
        }
    }

    // The frame given to the step routine as the one the animation goes on to, its time up, which it then takes in itself;
    // once it has, held
    inline void Show(Board &b, int, uint32_t frame) {
        const AofModel &m = TheAofModel();
        Still(b, kFighter, kPieces);
        if (!frame) {
            EndThrown(b);
            SetByte(b, kPieces + m.facing, Byte(b, kPieces + m.facing) | 1);
            SetByte(b, kFighter + m.state, m.waits);
            SetByte(b, m.over ? kFighter + m.over : kPieces + m.flags, 0x80);
            return;
        }
        const uint32_t number = NumberOf(frame), n = frame & 0xFF;
        const bool same = static_cast<uint32_t>(Word(b, kPieces + m.number) & 0xFFFF) == number;
        const int shown = same ? Byte(b, kPieces + m.frame) : -1;
        SetByte(b, kPieces + m.request, 0);
        if (!same) {
            EndThrown(b);
        }
        if (shown == static_cast<int>(n)) {
            SetByte(b, kPieces + m.speed, Byte(b, kPieces + m.speed) | 0x80);
            return;
        }
        // (a frame may turn the fighter round for those after it)
        if (shown < 0 || shown + 1 != static_cast<int>(n)) {
            SetByte(b, kPieces + m.facing, Byte(b, kPieces + m.facing) | 1);
        }
        SetWord(b, kPieces + m.number, static_cast<uint16_t>(number));
        SetByte(b, kPieces + m.frame, static_cast<uint8_t>(n - 1));
        SetByte(b, kPieces + m.speed, 1);
        if (m.fine) {
            SetByte(b, kPieces + m.speed + 1, 0);
            SetWord(b, kPieces + m.time, 0);
        } else {
            SetByte(b, kPieces + m.time, 1);
        }
    }

    // Player 2 doing nothing and not drawn, near enough for the picture not to be zoomed out, and
    // with nothing to be hit or pushed away by (the box that pushes is far up)
    inline void KeepBoth(Board &b, bool shadow) {
        const AofModel &m = TheAofModel();
        const uint32_t two = kFighter + kSide, pieces = kPieces + kPlayer2;
        Still(b, two, pieces);
        const uint32_t x = static_cast<uint32_t>(Word(b, kFighter + m.x) & 0xFFFF) + 0x20;
        SetLong(b, two + m.x, x << 16);
        SetLong(b, pieces + m.x, x << 16);
        for (uint32_t at = pieces; at <= pieces + m.push; at += kSide) {
            SetWord(b, at, m.nothing);
            SetByte(b, at + m.boxOn, 0);
        }
        SetWord(b, pieces + m.push + m.boxTop, 0x7000);
        SetWord(b, pieces + m.push + m.boxTop + 2, 0x7000);
        SetWord(b, kPieces + m.shadow, shadow ? m.shadowDrawn : m.nothing);
    }
    inline void BeginBoth(Board &b) {
        const AofModel &m = TheAofModel();
        const uint32_t x = static_cast<uint32_t>(Word(b, m.cameraX) + NeoVideo::kWidth / 2);
        SetLong(b, kFighter + m.x, x << 16);
        SetLong(b, kPieces + m.x, x << 16);
        SetByte(b, kFighter + m.facing, Byte(b, kFighter + m.facing) | 1);
        SetByte(b, kPieces + m.facing, Byte(b, kPieces + m.facing) | 1);
    }
} // namespace aof_model

// What is the same in both: the animations. The names, `choose`, `ready`, `anchor` and the palettes are the game's
inline model::Description AofDescription(const AofModel &f) {
    aof_model::TheAofModel() = f;
    model::Description m;
    m.lists = 1;
    m.begin = aof_model::BeginBoth;
    m.keep = aof_model::KeepBoth;
    m.animationAt = aof_model::AnimationOf;
    m.frameTime = aof_model::TimeOf;
    m.nextFrame = aof_model::AfterFrame;
    m.showFrame = aof_model::Show;
    return m;
}

} // namespace neogecomp::fight
