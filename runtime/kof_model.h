// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
//
// The model viewer (runtime/model.h) of the games on KOF '97's engine: how that engine keeps an animation, read from the
// games' own programs (KOF '98's step routine, 5BA6). A game gives a KofModel, its own addresses.
//
// A fighter's block (a4) has its character at +70, the action it is in at +72, and what the step routine keeps: the
// character and action as they were begun (+76, +78: another there begins it again), how far into the action's records it
// is (+74, bytes), the frames left of the one shown (+7A), and bit 7 of +7C once the action is over. An action is a number;
// the character's table of words (in the program) gives its list's number, and the character's table of lists (a long
// each, in a bank) where it is. A list's records are 6 bytes: the time (one less than the frames of the game), a byte, the
// picture's number, two bytes of flags; or, the first byte negative, something to do: FF goes round, FE ends, the others
// (a box, a sound, a move, an object) are gone past.
#pragma once

#include "fight.h"
#include "model.h"

#include <algorithm>
#include <vector>

namespace neogecomp::fight {

struct KofModel {
    uint32_t lists = 0;      // the characters' tables of words, a long each, in the program
    uint32_t records = 0;    // the characters' tables of lists, a long each, in the bank
    uint32_t bank = 0;       // where that bank is in the program ROMs (what is seen at 200000)
    int actions = 0x200;     // how many actions a character has
    // The routines a fighter's block begins with the address of: the one that begins standing, and the one that steps the
    // action and has the fighter drawn, nothing else
    // (and an `rts`: a fighter that does nothing and is not drawn)
    uint32_t stand = 0, step = 0, nothing = 0;
    uint32_t player1 = 0x108100, playerSpace = 0x200;
    // The objects of the round that are not wanted, by their routines: the shadows' (the fighter each is of at +84, the
    // palette FE at +3A), and the team waiting beside the fight
    uint32_t shadow = 0;
    std::vector<uint32_t> others;
    uint32_t objects = 0x100100; // (the objects' blocks, up to the fighters')
    uint32_t screenLeft = 0; // the camera, across (Facts' own)
    int groundLevel = 16;    // the picture's row 0 in the fighters' height (+26)
};

// (the game's: one a program)
inline KofModel &TheKofModel() {
    static KofModel k;
    return k;
}

namespace kof_model {
    inline uint8_t ByteAt(const Board &b, uint32_t at) {
        at &= 0xFFFFFF;
        const size_t place = at < 0x200000 ? at : TheKofModel().bank + (at & 0xFFFFF);
        return place < b.program.size() ? b.program[place] : 0xFF;
    }
    inline uint32_t WordAt(const Board &b, uint32_t at) {
        return static_cast<uint32_t>(ByteAt(b, at)) << 8 | ByteAt(b, at + 1);
    }
    inline uint32_t LongAt(const Board &b, uint32_t at) {
        return WordAt(b, at) << 16 | WordAt(b, at + 2);
    }
    inline void SetLong(Board &b, uint32_t at, uint32_t value) {
        SetWord(b, at, static_cast<uint16_t>(value >> 16));
        SetWord(b, at + 2, static_cast<uint16_t>(value));
    }
    constexpr int kMost = 0x100; // (records of an action looked at)

    // (a frame of an action, as the viewer has it: never 0, a later one of the same action larger)
    inline uint32_t FrameOf(int action, int record) {
        return 0x1000000u | static_cast<uint32_t>(action) << 12 | static_cast<uint32_t>(record);
    }
    inline int ActionOf(uint32_t frame) {
        return static_cast<int>(frame >> 12 & 0xFFF);
    }
    inline uint32_t Table(const Board &b, int character) {
        return LongAt(b, TheKofModel().lists + 4 * static_cast<uint32_t>(character));
    }
    inline uint32_t List(const Board &b, int character, int action) {
        const KofModel &k = TheKofModel();
        const uint32_t number = WordAt(b, Table(b, character) + 2 * static_cast<uint32_t>(action));
        return LongAt(b, LongAt(b, k.records + 4 * static_cast<uint32_t>(character)) + 4 * number);
    }
    // The first of the list's frames from `record` on (0: it ends first; `round`: it goes round, to its beginning)
    inline uint32_t FrameFrom(const Board &b, int character, int action, int record, bool round) {
        const uint32_t list = List(b, character, action);
        if (list < 0x200000 || list >= 0x300000) {
            return 0;
        }
        for (; record < kMost; record++) {
            const uint8_t first = ByteAt(b, list + 6 * static_cast<uint32_t>(record));
            if (first < 0x80) {
                return FrameOf(action, record);
            }
            if (first == 0xFF && round) {
                return FrameFrom(b, character, action, 0, false);
            }
            if (first >= 0xFE) {
                return 0;
            }
        }
        return 0;
    }
    inline uint32_t AnimationAt(const Board &b, int character, int list, int index) {
        const int action = list * 256 + index;
        if (action >= TheKofModel().actions) {
            return 0;
        }
        // (several actions are the same list, one after another: shown once)
        const uint32_t at = List(b, character, action);
        for (int before = action - 1; before >= 0 && before > action - 8; before--) {
            if (List(b, character, before) == at) {
                return 0;
            }
        }
        return FrameFrom(b, character, action, 0, false);
    }
    inline int FrameTime(const Board &b, int character, uint32_t frame) {
        return ByteAt(b, List(b, character, ActionOf(frame)) + 6 * (frame & 0xFFF)) + 1;
    }
    inline uint32_t NextFrame(const Board &b, int character, uint32_t frame) {
        return FrameFrom(b, character, ActionOf(frame), static_cast<int>(frame & 0xFFF) + 1, true);
    }

    // The frame given to the step routine as the action's next one, which it then takes in itself; once it has, its time
    // held, so that it never gets to the one after
    inline void ShowFrame(Board &b, int character, uint32_t frame) {
        const KofModel &k = TheKofModel();
        const uint32_t at = k.player1;
        if (!frame) {
            SetLong(b, at, k.stand);
            return;
        }
        SetLong(b, at, k.step);
        SetLong(b, at + 0x20, 0); // (on the ground, and moving nowhere)
        SetLong(b, at + 0x50, 0);
        SetLong(b, at + 0x54, 0);
        const uint16_t action = static_cast<uint16_t>(ActionOf(frame)), place = static_cast<uint16_t>(6 * (frame & 0xFFF));
        const bool there = Word(b, at + 0x72) == static_cast<int16_t>(action) && Word(b, at + 0x78) == static_cast<int16_t>(action) &&
                           Word(b, at + 0x74) == static_cast<int16_t>(place);
        SetByte(b, at + 0x7C, Byte(b, at + 0x7C) & 0x7F);
        if (there) {
            SetByte(b, at + 0x7A, 0x40);
            return;
        }
        SetWord(b, at + 0x72, action);
        SetWord(b, at + 0x76, static_cast<uint16_t>(Word(b, at + 0x70)));
        SetWord(b, at + 0x78, action);
        SetWord(b, at + 0x74, static_cast<uint16_t>(place - 6));
        SetWord(b, at + 0x7A, 0);
    }

    // The second fighter beside the first (the camera goes by the two of them), neither drawn, stepped nor hitting
    // anything; and what else the round has around them put away
    inline void Keep(Board &b, bool shadow) {
        const KofModel &k = TheKofModel();
        const uint32_t one = k.player1, two = one + k.playerSpace;
        SetLong(b, two, k.nothing);
        SetWord(b, two + 0x18, static_cast<uint16_t>(Word(b, one + 0x18) + 0x20));
        SetWord(b, two + 0x44, 0);
        for (uint32_t n = 0; n < 5; n++) {
            SetByte(b, two + 0xA4 + n, 0); // (its box that pushes the other away)
        }
        SetLong(b, two + 0x20, 0);
        for (uint32_t at = k.objects; at < one; at += k.playerSpace) {
            const uint32_t routine = static_cast<uint32_t>(Word(b, at) & 0xFFFF) << 16 | static_cast<uint32_t>(Word(b, at + 2) & 0xFFFF);
            const uint32_t of = static_cast<uint32_t>(Word(b, at + 0x86) & 0xFFFF);
            if (routine == k.shadow && (of != (one & 0xFFFF) || !shadow)) {
                SetLong(b, at, k.nothing);
            } else if (routine == k.nothing && shadow && of == (one & 0xFFFF) && Byte(b, at + 0x3A) == 0xFE) {
                SetLong(b, at, k.shadow);
            } else if (std::find(k.others.begin(), k.others.end(), routine) != k.others.end()) {
                SetLong(b, at, k.nothing);
            }
        }
    }
    inline void Begin(Board &b) {
        // (in the middle of what the camera has: it is the stage's own object's, and moves only as the fighters do)
        const KofModel &k = TheKofModel();
        SetWord(b, k.player1 + 0x18, static_cast<uint16_t>(Word(b, k.screenLeft) + NeoVideo::kWidth / 2));
        SetByte(b, k.player1 + 0x31, Byte(b, k.player1 + 0x31) | 1); // (facing right)
    }
    inline void Anchor(const Board &b, int &x, int &y) {
        const KofModel &k = TheKofModel();
        x = Word(b, k.player1 + 0x18) - Word(b, k.screenLeft);
        y = Word(b, k.player1 + 0x26) - k.groundLevel;
    }
} // namespace kof_model

// What is the same in all of them: the animations and the picture. The names, `choose` and `ready` are the game's
inline model::Description KofDescription(const KofModel &k) {
    TheKofModel() = k;
    model::Description m;
    m.lists = (k.actions + 255) / 256;
    m.begin = kof_model::Begin;
    m.keep = kof_model::Keep;
    m.animationAt = kof_model::AnimationAt;
    m.frameTime = kof_model::FrameTime;
    m.nextFrame = kof_model::NextFrame;
    m.showFrame = kof_model::ShowFrame;
    // (player 1's sprites are in palettes 10 to 16, player 2's in 30 to 36; 17 and 37 are the faces beside the life bars)
    m.kind = [](uint8_t palette) {
        return palette >= 0x10 && palette < 0x17                                                 ? NeoVideo::Parts::Model
               : palette == 0x17 || (palette >= 0x30 && palette < 0x38) ? NeoVideo::Parts::Neither
                                                                                                 : NeoVideo::Parts::Stage;
    };
    m.anchor = kof_model::Anchor;
    return m;
}

} // namespace neogecomp::fight
