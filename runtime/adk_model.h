// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
//
// The model viewer (runtime/model.h) of the World Heroes games: how their engine keeps an animation, read from the games'
// own programs (World Heroes Perfect's: the routine that begins an action, 15404, and the one that steps it, 15650).
//
// A fighter is an object of 100 bytes from 100000 (its height +00 and place across +02, 1/128 pixel, its routine +04, its
// picture +08, its speeds +0C to +12, the palette it is drawn in in place of its own +20, bit 7 of +21 facing left, its scale +26 and +27, +28 not 0
// while it is there), and what is only a fighter's is 6000 past it: +64 of the object the first of its character's
// actions, +60DA the action it is in, +60D0 where in the action's list it is, +60DC how many of its records it has gone
// through, +60E0 the time left (the high byte; a unit a frame), and at +60E6 some code of its own: the step routine
// called, then a jump to what the action does by the controls (+60F4 the address).
// An action's list is records of words: the picture, a long of what the fighter is doing (+60D4), commands (negative,
// each with its own number of bytes after it) and the time, one less than the frames of the game. In a picture's place,
// FFFD is the same picture again, FFFE goes back to a record (so many times, or for ever), FFFF ends, and the others go
// on to another action. Two commands leave the picture to something that goes on by itself while the action does: one names a
// cycle (standing, walking: pictures and their own times), one a row of pictures by how fast the fighter rises or falls.
#pragma once

#include "one_game.h"
#include "fight.h"
#include "model.h"

#include <algorithm>
#include <vector>

namespace neogecomp::fight {
inline namespace NEOGECOMP_ONE_GAME {

struct AdkModel {
    uint32_t actions = 0;    // every action's list, a long each
    uint32_t firsts = 0;     // each character's first action, a word each
    int perCharacter = 0x180;
    uint32_t extra = 0;      // how many bytes follow each command, a word at the command's number
    // The two commands that leave the picture to a cycle, or to the fighter's fall, and their tables, a long each
    int cycle = 56, fall = 52;
    uint32_t cycles = 0, falls = 0;
    int drawnAs = 0;         // the command whose word is a palette in place of the picture's own (+20: a flash), if any
    // What each action does by the controls: a long an action; or, with `kinds`, that is a byte an action, the long's number
    uint32_t controls = 0, kinds = 0;
    uint32_t step = 0;       // the step routine
    uint32_t fighter = 0;    // a fighter's routine, and an `rts`
    uint32_t nothing = 0;
    int standing = 4;        // the action of standing
    uint32_t ground = 0x10C102;
    int above = 0;           // (a fighter's height on the ground is so much more)
    int beside = 0x20 * 128; // (how far to the right the second fighter is kept)
    int across = 0, down = 0; // (from a fighter's place to between its feet, in pixels)
    // Each fighter's shadow, an object, and its routine (in World Heroes 2 and Jet one is the two's by turns, +29 whose)
    uint32_t shadows[2] = {}, shadow = 0;
    // The pictures' records, a long each at the picture's number, and where in one its rows, columns, kind and palette are
    uint32_t pictures = 0, record = 4;
    int fighters = 0;        // (how many characters there are)
    int turns = -1;          // the character that turns into the others, if there is one
    int marks = 0xFF00;      // (a word from here on is no picture, in a cycle or a fall)
    std::vector<int> faces;  // the faces by the life bars, in the fighters' own palettes: their sprites
    uint8_t firstPalette = 0x10, lastPalette = 0xBF; // (the characters', and what flashes them)
    uint8_t firstFlash = 1, lastFlash = 0;             // (more that flash them)
};

inline AdkModel &TheAdkModel() {
    static AdkModel k;
    return k;
}

namespace adk_model {
    constexpr uint32_t kOne = 0x100000, kTwo = 0x100100;
    constexpr size_t kMost = 0x100; // (records of an action looked at, and pictures shown)

    // The program as the 68000 sees it (200000 on: the second megabyte)
    inline uint8_t ByteAt(const Board &b, uint32_t at) {
        at = (at & 0xFFFFFF) >= 0x200000 ? (at & 0xFFFFFF) - 0x100000 : at;
        return at < b.program.size() ? b.program[at] : 0xFF;
    }
    inline uint32_t WordAt(const Board &b, uint32_t at) {
        return static_cast<uint32_t>(ByteAt(b, at)) << 8 | ByteAt(b, at + 1);
    }
    inline uint32_t LongAt(const Board &b, uint32_t at) {
        return WordAt(b, at) << 16 | WordAt(b, at + 2);
    }
    inline uint32_t Long(const Board &b, uint32_t at) {
        return static_cast<uint32_t>(Word(b, at) & 0xFFFF) << 16 | static_cast<uint32_t>(Word(b, at + 2) & 0xFFFF);
    }
    inline void SetLong(Board &b, uint32_t at, uint32_t value) {
        SetWord(b, at, static_cast<uint16_t>(value >> 16));
        SetWord(b, at + 2, static_cast<uint16_t>(value));
    }

    inline uint16_t Ground(const Board &b) {
        return static_cast<uint16_t>(Word(b, TheAdkModel().ground) + TheAdkModel().above);
    }

    // (the game's own number of a character: the first is 1)
    inline uint32_t First(const Board &b, int character) {
        return WordAt(b, TheAdkModel().firsts + 2 * static_cast<uint32_t>(character + 1));
    }
    inline uint32_t List(const Board &b, uint32_t action) {
        const uint32_t at = LongAt(b, TheAdkModel().actions + 4 * action);
        return at >= 0x1000 && at < 0x300000 && !(at & 1) ? at : 0;
    }

    // A record: the picture (none: the one before it goes on), its time, or what it is instead of a picture
    struct Record {
        enum Kind { Picture, Ends, Back, On } kind = Ends;
        bool own = false; // (it has a picture of its own)
        uint32_t picture = 0, doing = 0, after = 0;
        uint8_t drawn = 0;
        int time = 0, cycle = -1, fall = -1;
        int to = 0, times = 0; // (Back)
    };
    // The record at `at`; `drawn`: the palette the one before it left
    inline Record Read(const Board &b, uint32_t at, uint8_t drawn) {
        const AdkModel &k = TheAdkModel();
        Record r;
        r.drawn = drawn;
        const uint32_t first = WordAt(b, at);
        at += 2;
        if (first == 0xFFFE) {
            r.kind = Record::Back;
            r.times = ByteAt(b, at);
            r.to = ByteAt(b, at + 1);
            r.after = at + 2;
            return r;
        }
        if (static_cast<int>(first) >= k.marks && first != 0xFFFD) {
            r.kind = first == 0xFFFF ? Record::Ends : Record::On;
            return r;
        }
        r.own = first != 0xFFFD;
        r.picture = first;
        r.doing = LongAt(b, at);
        at += 4;
        for (int n = 0; n < 64; n++) {
            const uint32_t word = WordAt(b, at);
            at += 2;
            if (word < 0x8000) {
                r.kind = Record::Picture;
                r.time = static_cast<int>(word & 0xFF);
                r.after = at;
                return r;
            }
            const int command = static_cast<int>(0x10000 - word);
            if (command > 0xC0) {
                break;
            }
            if (command == k.drawnAs) {
                r.drawn = ByteAt(b, at + 1);
            } else if (command == k.cycle) {
                r.cycle = static_cast<int>(WordAt(b, at));
            } else if (command == k.fall) {
                r.fall = static_cast<int>(WordAt(b, at));
            }
            at += WordAt(b, k.extra + static_cast<uint32_t>(command));
        }
        return r; // (no list of the game's: ends)
    }

    // An action as the viewer shows it: its pictures one after another, and the one it goes round to after the last (-1: ends)
    struct Shown {
        struct Step {
            uint32_t picture;
            uint8_t drawn;
            int time;
        };
        std::vector<Step> steps;
        int round = -1;
    };
    constexpr int kFallTime = 6; // (frames a picture of a fall is shown for here: in the game, for as long as its speed lasts)

    // The palette a picture is drawn in: a word's high byte for the whole of it, or, in a record of kind 2 or 3, after a word more
    inline uint8_t PaletteOf(const Board &b, const Shown::Step &s) {
        const AdkModel &k = TheAdkModel();
        const uint32_t at = LongAt(b, k.pictures + s.picture) + k.record;
        return s.drawn ? s.drawn : ByteAt(b, at + (ByteAt(b, at + 2) & 2 ? 4 : 3));
    }

    inline bool OfCharacters(uint8_t palette) {
        const AdkModel &k = TheAdkModel();
        return (palette >= k.firstPalette && palette <= k.lastPalette) || (palette >= k.firstFlash && palette <= k.lastFlash);
    }

    inline Shown Whole(const Board &b, uint32_t action) {
        const AdkModel &k = TheAdkModel();
        Shown s;
        std::vector<int> firsts; // (each record's first step, -1: none)
        uint32_t at = List(b, action);
        uint8_t drawn = 0;
        int fall = -1, cycleAt = -1;
        while (at && firsts.size() < kMost && s.steps.size() < kMost) {
            const Record r = Read(b, at, drawn);
            const int step = static_cast<int>(s.steps.size());
            if (r.kind == Record::Back && !r.times) {
                // (a cycle it stays in goes round by itself)
                s.round = r.to < static_cast<int>(firsts.size()) ? firsts[static_cast<size_t>(r.to)] : -1;
                if (r.to == static_cast<int>(firsts.size()) - 1 && cycleAt >= 0) {
                    s.round = cycleAt;
                }
                break;
            }
            if (r.kind == Record::Ends || r.kind == Record::On) {
                break;
            }
            at = r.after;
            firsts.push_back(-1);
            if (r.kind == Record::Back) {
                continue; // (so many times through, then past: shown once)
            }
            drawn = r.drawn;
            cycleAt = -1;
            if (r.cycle >= 0) {
                uint32_t from = LongAt(b, k.cycles + 4 * static_cast<uint32_t>(r.cycle));
                for (int n = 0; n < 32; n++) {
                    const uint32_t picture = WordAt(b, from);
                    if (static_cast<int>(picture) >= k.marks) {
                        cycleAt = picture == 0xFFFF ? -1 : step + static_cast<int>(picture & 0xFF);
                        break;
                    }
                    for (from += 2; WordAt(b, from) >= 0x8000 && n < 32; n++) {
                        from += 2 + WordAt(b, k.extra + 0x10000 - WordAt(b, from));
                    }
                    s.steps.push_back({picture, drawn, (ByteAt(b, from) & 0x7F) + 1});
                    from += 2;
                }
            } else if (r.fall >= 0) {
                if (r.fall == fall) {
                    continue; // (the same again: it goes on)
                }
                for (uint32_t from = LongAt(b, k.falls + 4 * static_cast<uint32_t>(r.fall)), n = 0; n < 32 && static_cast<int>(WordAt(b, from)) < k.marks; n++, from += 4) {
                    s.steps.push_back({WordAt(b, from), drawn, kFallTime});
                }
            } else if (r.own) {
                s.steps.push_back({r.picture, drawn, r.time + 1});
            } else if (!s.steps.empty()) {
                s.steps.push_back({s.steps.back().picture, drawn, r.time + 1});
            }
            fall = r.fall;
            if (static_cast<int>(s.steps.size()) > step) {
                firsts.back() = step;
            }
        }
        // (one picture held at the end: over, for the viewer to begin it again)
        const int last = static_cast<int>(s.steps.size()) - 1;
        bool moves = false;
        for (int n = std::max(s.round, 0); n < last; n++) {
            moves = moves || s.steps[static_cast<size_t>(n)].picture != s.steps[static_cast<size_t>(last)].picture;
        }
        if (!moves && s.round > 0) {
            s.round = -1;
        }
        return s;
    }
    // Each character's own palette: the one it stands in
    inline const std::vector<uint8_t> &Palettes(const Board &b) {
        static std::vector<uint8_t> own;
        const AdkModel &k = TheAdkModel();
        for (int n = static_cast<int>(own.size()); n < k.fighters; n++) {
            const Shown s = Whole(b, First(b, n) + static_cast<uint32_t>(k.standing));
            own.push_back(s.steps.empty() ? 0 : PaletteOf(b, s.steps.back()));
        }
        return own;
    }
    // An action without the pictures of the other characters. Where a character has no action of its own for something, the
    // table has another's there (most often Kim Dragon's or Hanzou's), and past its last it has the next character's first
    inline Shown Expand(const Board &b, int character, uint32_t action) {
        const Shown whole = Whole(b, action);
        const AdkModel &k = TheAdkModel();
        const std::vector<uint8_t> &palettes = Palettes(b);
        const uint8_t own = palettes[static_cast<size_t>(character)];
        Shown s;
        for (int n = 0; n < static_cast<int>(whole.steps.size()); n++) {
            if (n == whole.round) {
                s.round = static_cast<int>(s.steps.size());
            }
            const Shown::Step &step = whole.steps[static_cast<size_t>(n)];
            const uint8_t palette = PaletteOf(b, step);
            // (nor in the colours of a stage: Geegus has them half way to each of the others, and the viewer can't tell him by them)
            const bool others = character != k.turns && palette != own && std::find(palettes.begin(), palettes.end(), palette) != palettes.end();
            if (!others && (!palette || OfCharacters(palette))) {
                s.steps.push_back(step);
            }
        }
        if (s.round >= static_cast<int>(s.steps.size())) {
            s.round = -1;
        }
        // (palette 0 is the empty picture's: nothing to show, if there is no other)
        if (std::all_of(s.steps.begin(), s.steps.end(), [&](const Shown::Step &step) { return !PaletteOf(b, step); })) {
            s.steps.clear();
        }
        return s;
    }
    inline const Shown &ShownOf(const Board &b, int character, int action) {
        static Shown shown;
        static uint32_t of = ~0u;
        const uint32_t whole = First(b, character) + static_cast<uint32_t>(action);
        if (of != whole) {
            of = whole;
            shown = Expand(b, character, whole);
        }
        return shown;
    }

    // (a frame of an action, as the viewer has it: never 0, a later one of the same action larger)
    inline uint32_t FrameOf(int action, int step) {
        return 0x1000000u | static_cast<uint32_t>(action) << 12 | static_cast<uint32_t>(step);
    }
    inline Shown::Step StepOf(const Board &b, int character, uint32_t frame) {
        const Shown &s = ShownOf(b, character, static_cast<int>(frame >> 12 & 0xFFF));
        const size_t step = frame & 0xFFF;
        return step < s.steps.size() ? s.steps[step] : Shown::Step{0, 0, 1};
    }
    inline uint32_t AnimationAt(const Board &b, int character, int list, int index) {
        const int action = list * 256 + index;
        if (action >= TheAdkModel().perCharacter) {
            return 0;
        }
        // (several actions are the same list: shown once)
        const uint32_t first = First(b, character), at = List(b, first + static_cast<uint32_t>(action));
        for (int before = 0; before < action; before++) {
            if (List(b, first + static_cast<uint32_t>(before)) == at) {
                return 0;
            }
        }
        return ShownOf(b, character, action).steps.empty() ? 0 : FrameOf(action, 0);
    }
    inline int FrameTime(const Board &b, int character, uint32_t frame) {
        return StepOf(b, character, frame).time;
    }
    inline uint32_t NextFrame(const Board &b, int character, uint32_t frame) {
        const int action = static_cast<int>(frame >> 12 & 0xFFF), next = static_cast<int>(frame & 0xFFF) + 1;
        const Shown &s = ShownOf(b, character, action);
        return next < static_cast<int>(s.steps.size()) ? FrameOf(action, next) : s.round >= 0 ? FrameOf(action, s.round) : 0;
    }

    // Standing begun, as the game's own routine begins an action
    inline void Stand(Board &b, int character) {
        const AdkModel &k = TheAdkModel();
        const uint32_t own = kOne + 0x6000, action = First(b, character) + static_cast<uint32_t>(k.standing);
        const Record r = Read(b, List(b, action), 0);
        const uint32_t control = k.kinds ? 4u * (ByteAt(b, k.kinds + action) & 0x3F) : 4u * action;
        SetByte(b, own + 0x76, 0xFF);
        SetWord(b, own + 0xDA, static_cast<uint16_t>(action));
        SetWord(b, kOne + 0x66, static_cast<uint16_t>(k.standing));
        SetLong(b, own + 0xF4, LongAt(b, k.controls + control));
        SetLong(b, own + 0xD0, r.after);
        SetLong(b, own + 0xD4, r.doing);
        SetByte(b, own + 0xDC, 0);
        SetByte(b, own + 0xDD, Byte(b, own + 0xDD) & 0x7F);
        SetWord(b, own + 0xE0, static_cast<uint16_t>(r.time << 8));
        SetWord(b, own + 0xE2, 0);
        SetByte(b, own + 0xE5, 0);
        SetWord(b, own + 0xE6, 0x4EB9); // (jsr the step routine)
        SetLong(b, own + 0xE8, k.step);
        for (uint32_t n = 0xEC; n < 0xF2; n += 2) {
            SetWord(b, own + n, 0x4E71); // (nop)
        }
        SetWord(b, own + 0xF2, 0x4EF9); // (jmp what the action does)
        SetByte(b, own + 0xC0, 0);
        SetWord(b, own + 0xFC, 0);
        SetWord(b, own + 0xFE, 0);
        SetLong(b, own + 0xCA, 0); // (its cycle, from its beginning)
        SetByte(b, kOne + 0x20, 0);
        SetLong(b, kOne + 4, k.fighter);
    }

    // A frame: the fighter's own routine put away, its picture written, on the ground and moving nowhere
    inline void ShowFrame(Board &b, int character, uint32_t frame) {
        SetWord(b, kOne, Ground(b));
        SetLong(b, kOne + 0x0C, 0);
        SetLong(b, kOne + 0x10, 0);
        SetWord(b, kOne + 0x26, 0xFFFF);
        if (!frame) {
            Stand(b, character);
            return;
        }
        const Shown::Step s = StepOf(b, character, frame);
        SetLong(b, kOne + 4, TheAdkModel().nothing);
        SetWord(b, kOne + 8, static_cast<uint16_t>(s.picture));
        SetByte(b, kOne + 0x20, s.drawn);
    }

    // The second fighter not there, a little way to the right of the first (the camera and the way the first faces go by it)
    inline void Keep(Board &b, bool shadow) {
        const AdkModel &k = TheAdkModel();
        SetLong(b, kTwo + 4, k.nothing);
        SetByte(b, kTwo + 0x28, 0);
        SetWord(b, kTwo + 2, static_cast<uint16_t>(Word(b, kOne + 2) + k.beside));
        SetWord(b, kTwo, Ground(b));
        for (uint32_t at : k.shadows) {
            if (!at) {
                continue; // (the game keeps them itself)
            }
            const bool shown = shadow && at == k.shadows[0];
            SetLong(b, at + 4, shown ? k.shadow : k.nothing);
            SetByte(b, at + 0x29, 0);
            if (!shown) {
                SetLong(b, at, 0); // (as the game puts one away)
            }
        }
        // (drawn once, as the round began: made no lines high)
        for (int sprite : k.faces) {
            b.video.s.vram[0x8200 + sprite] &= ~0x3F;
        }
    }
    inline void Begin(Board &b) {
        SetWord(b, kOne + 2, static_cast<uint16_t>((128 + NeoVideo::kWidth / 2 - TheAdkModel().across) * 128));
        SetByte(b, kOne + 0x21, Byte(b, kOne + 0x21) & 0x7F); // (facing right)
    }
    inline void Anchor(const Board &b, int &x, int &y) {
        x = (Word(b, kOne + 2) & 0xFFFF) / 128 - 128 + TheAdkModel().across;
        y = 352 - (Word(b, kOne) & 0xFFFF) / 128 + TheAdkModel().down;
    }
} // namespace adk_model

// What is the same in all of them: the animations and the picture. The names, `choose` and `ready` are the game's
inline model::Description AdkDescription(const AdkModel &k) {
    TheAdkModel() = k;
    model::Description m;
    m.lists = (k.perCharacter + 255) / 256;
    m.begin = adk_model::Begin;
    m.keep = adk_model::Keep;
    m.animationAt = adk_model::AnimationAt;
    m.frameTime = adk_model::FrameTime;
    m.nextFrame = adk_model::NextFrame;
    m.showFrame = adk_model::ShowFrame;
    // (each character has palettes of its own, whichever side it is on)
    m.kind = [](uint8_t palette) {
        return adk_model::OfCharacters(palette) ? NeoVideo::Parts::Model : NeoVideo::Parts::Stage;
    };
    m.anchor = adk_model::Anchor;
    return m;
}

} // namespace NEOGECOMP_ONE_GAME
} // namespace neogecomp::fight
