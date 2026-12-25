// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
//
// The model viewer (runtime/model.h) of Fatal Fury 2 and Fatal Fury Special, on one engine: how it keeps an animation,
// read from the games' own programs (Fatal Fury Special's: an action begun at 63C4, stepped at 643A, its lists taken up at
// 649E, a frame of it at 6574; Fatal Fury 2's at 8728, 877C, 87C4 and 886C). A game gives a Fury2Model, its own addresses.
// Fatal Fury 3 and the Real Bouts are later (runtime/fury_model.h).
//
// A fighter's block (a4) has its character at +5C, the action it is in at +6A, the action's row (+6C, and +6E: another
// there begins it again), where its frames' list and their times are (+70 and +74), the time the frame shown has left
// (+79), its number (+7A), its flags (+7C) and bit 7 of +8E once the action is over; Fatal Fury 2 has all from +6A to +7C
// two bytes earlier. A character's table of words gives an action's row (0: it has none), which gives where in the list
// its frames are, 4 bytes each: the flags and the picture, and the set it is of. Another table gives where the times of the
// action's frames are, a word each.
#pragma once

#include "one_game.h"
#include "fight.h"
#include "fury_model.h"

namespace neogecomp::fight {
inline namespace NEOGECOMP_ONE_GAME {

struct Fury2Model {
    uint32_t rows = 0;  // the characters' tables of rows, a long each
    uint32_t times = 0; // the characters' times, two longs each: a table of where they are, and what from
    // The rows' places in the list of frames (words), and the list; and those of the last characters, from `later` on
    uint32_t places = 0, list = 0, laterPlaces = 0, laterList = 0;
    int later = 0, perPlace = 4; // (what a place is a multiple of)
    // The routines a fighter's block begins with the address of: the one that begins standing, the one that steps the
    // action and has the fighter drawn, nothing else, and an `rts`
    uint32_t stand = 0, step = 0, nothing = 0;
    int earlier = 0;    // how much earlier in the block the action's part is
    int over = 1;       // what a frame's time says more than its frames of the game, less 1 (0: it is them)
    uint32_t moved = 0; // the byte that says which way the stick was last, for standing to be begun again (0: none)
    // The routine that draws a shadow, an object of its own, and what the first word at +8 of each player's says it is (the
    // fighter it is of is after it)
    uint32_t shadow = 0;
    uint16_t shadow1 = 0, shadow2 = 0;
    uint8_t shadowPalette = 0; // (nothing else's: the stage's part of the picture, left out with it)
    uint32_t player1 = 0x100400, player2 = 0x100500, stage = 0x100B00;
};

inline Fury2Model &TheFury2Model() {
    static Fury2Model f;
    return f;
}

namespace fury2_model {
    using namespace fury_model;

    inline uint32_t Characters(uint32_t table, int each, int character) {
        return table + static_cast<uint32_t>(each * (character + 1)); // (the viewer's are the game's from 1 on)
    }
    inline uint32_t RowOf(const Board &b, int character, int action) {
        return WordAt(b, LongAt(b, Characters(TheFury2Model().rows, 4, character)) + 2 * static_cast<uint32_t>(action));
    }
    // How many actions the character's table has: up to the table of its times, which follows it
    inline int ActionsOf(const Board &b, int character) {
        const uint32_t from = LongAt(b, Characters(TheFury2Model().rows, 4, character));
        const uint32_t to = LongAt(b, Characters(TheFury2Model().times, 8, character));
        return to > from && to - from < 0x800 ? static_cast<int>((to - from) / 2) : 0;
    }
    inline uint32_t TimesOf(const Board &b, int character, int action) {
        const uint32_t at = Characters(TheFury2Model().times, 8, character);
        return LongAt(b, at + 4) + WordAt(b, LongAt(b, at) + 2 * static_cast<uint32_t>(action));
    }
    inline uint32_t ListOf(const Board &b, int character, int action) {
        const Fury2Model &f = TheFury2Model();
        const bool later = character + 1 >= f.later;
        return (later ? f.laterList : f.list) +
               static_cast<uint32_t>(f.perPlace) * WordAt(b, (later ? f.laterPlaces : f.places) + 2 * RowOf(b, character, action));
    }
    inline uint32_t AnimationOf(const Board &b, int character, int list, int index) {
        const int action = list * 256 + index;
        if (action >= ActionsOf(b, character) || !RowOf(b, character, action)) {
            return 0;
        }
        // (several actions are the same one: shown once)
        for (int before = 0; before < action; before++) {
            if (RowOf(b, character, before) == RowOf(b, character, action) && TimesOf(b, character, before) == TimesOf(b, character, action)) {
                return 0;
            }
        }
        return FrameOf(action, 0);
    }
    inline int TimeOf(const Board &b, int character, uint32_t frame) {
        return std::max(1, static_cast<int>(ByteAt(b, TimesOf(b, character, ActionOf(frame)) + 2 * (frame & 0xFF) + 1)) + TheFury2Model().over);
    }
    inline uint32_t AfterFrame(const Board &b, int character, uint32_t frame) {
        const uint8_t flags = ByteAt(b, ListOf(b, character, ActionOf(frame)) + 4 * (frame & 0xFF));
        return flags & 0x40 ? FrameOf(ActionOf(frame), 0) : flags & 0x10 || static_cast<int>(frame & 0xFF) + 1 >= kFrames ? 0 : frame + 1;
    }

    // The frame given to the step routine as the one the action goes on to, which it then takes in itself; once it has, its
    // time held, so that it never gets to the one after
    inline void Show(Board &b, int character, uint32_t frame) {
        const Fury2Model &f = TheFury2Model();
        const uint32_t p = f.player1, at = p - static_cast<uint32_t>(f.earlier);
        if (!frame) {
            SetWord(b, at + 0x6E, 0xFFFF);
            SetByte(b, p + 0x8E, 0);
            if (f.moved) {
                SetByte(b, p + f.moved, 0xFF);
            }
            SetLong(b, p, f.stand);
            return;
        }
        SetLong(b, p, f.step);
        SetLong(b, p + 0x20, Long(b, p + 0x2C)); // (where it stands, on the ground, and moving nowhere)
        for (uint32_t n : {0x28u, 0x34u, 0x38u, 0x3Cu, 0x40u, 0x54u, 0x58u}) {
            SetWord(b, p + n, 0);
            if (n != 0x58) { // (+5C is the character)
                SetWord(b, p + n + 2, 0);
            }
        }
        const int action = ActionOf(frame), number = static_cast<int>(frame & 0xFF);
        const uint16_t row = static_cast<uint16_t>(RowOf(b, character, action));
        SetByte(b, p + 0x8E, 0);
        if (Word(b, at + 0x6A) == action && Word(b, at + 0x6E) == static_cast<int16_t>(row) && Word(b, at + 0x7A) == number) {
            SetByte(b, at + 0x79, 0x40);
            return;
        }
        SetWord(b, at + 0x6A, static_cast<uint16_t>(action));
        SetWord(b, at + 0x6C, row);
        SetWord(b, at + 0x6E, row);
        SetLong(b, at + 0x70, ListOf(b, character, action));
        SetLong(b, at + 0x74, TimesOf(b, character, action));
        SetByte(b, at + 0x79, f.over ? 0 : 1);
        SetWord(b, at + 0x7A, static_cast<uint16_t>(number - 1));
        SetByte(b, at + 0x7C, 0);
    }

    // Player 2 doing nothing and not drawn, to the right of player 1 (which faces it) and as near as the camera, which
    // follows both, keeps still for
    inline void KeepBoth(Board &b, bool shadow) {
        const Fury2Model &f = TheFury2Model();
        SetLong(b, f.player2, f.nothing);
        for (uint32_t n : {0x20u, 0x2Cu}) {
            SetWord(b, f.player2 + n, static_cast<uint16_t>(Word(b, f.player1 + 0x2C) + 0x50));
        }
        for (uint32_t at = 0x100300; at < 0x104100; at += 0x100) {
            const uint32_t of = Long(b, at + 8);
            const bool first = of == (static_cast<uint32_t>(f.shadow1) << 16 | (f.player1 & 0xFFFF));
            if (first || of == (static_cast<uint32_t>(f.shadow2) << 16 | (f.player2 & 0xFFFF))) {
                if (const uint32_t now = Long(b, at); now == f.shadow || now == f.nothing) {
                    SetLong(b, at, first && shadow ? f.shadow : f.nothing);
                }
            }
        }
    }
    inline void BeginBoth(Board &b) {
        const Fury2Model &f = TheFury2Model();
        for (uint32_t n : {0x20u, 0x2Cu}) {
            SetWord(b, f.player1 + n, static_cast<uint16_t>(Word(b, f.stage + 0x20) + NeoVideo::kWidth / 2));
        }
    }
    inline void AnchorOf(const Board &b, int &x, int &y) {
        const Fury2Model &f = TheFury2Model();
        // (+20 is where it is drawn, +2C where it stands: the actions of being thrown are drawn away from there)
        x = Word(b, f.player1 + 0x20) - Word(b, f.stage + 0x20);
        y = 224 - Word(b, f.player1 + 0x24) + Word(b, f.stage + 0x28);
    }
} // namespace fury2_model

// What is the same in both: the animations. The names, `choose`, `ready` and the palettes are the game's
inline model::Description Fury2Description(const Fury2Model &f) {
    TheFury2Model() = f;
    model::Description m;
    m.lists = 2;
    m.begin = fury2_model::BeginBoth;
    m.keep = fury2_model::KeepBoth;
    m.animationAt = fury2_model::AnimationOf;
    m.frameTime = fury2_model::TimeOf;
    m.nextFrame = fury2_model::AfterFrame;
    m.showFrame = fury2_model::Show;
    m.anchor = fury2_model::AnchorOf;
    m.kind = [](uint8_t palette) {
        return palette >= 0x10 && palette < 0x60 && palette != TheFury2Model().shadowPalette ? NeoVideo::Parts::Model : NeoVideo::Parts::Stage;
    };
    return m;
}

} // namespace NEOGECOMP_ONE_GAME
} // namespace neogecomp::fight
