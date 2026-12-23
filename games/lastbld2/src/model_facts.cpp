// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The Last Blade 2: its facts for the model viewer (runtime/model.h). Read from the game's own program: the routine that
// begins an action (02B9DE), the one that steps it (02BD1A), and the task that does all the fighters do (032F44).
//
// The table at 076134 has a long for each character: its actions, a long each, where each one's list is from the table on.
// A list is words: a picture's number (its low 12 bits; not negative), FFFF the end, where it stays, or something to do,
// by the low 6 bits of its first byte (the table at 0762B4): 1 the time of the pictures from here on, 3 the next picture
// moved, 16 and 17 round again so many times (none: for ever), 1F round to the beginning, the others (boxes, sounds,
// moves, objects) gone past here. A block has its action at 72, its list at 78 and how far into it it is at 7C.
//
// The fighters are drawn by what the step left at 10E3EC and 10E410 (the character, the picture, the scale, the turns and
// the palette). With bit 3 of 10EC01 on and 10E43C not 0 the task only draws them so (032F44): what the game has for a
// pause of its own.
#include "model_facts.h"

#include "../../../runtime/fight.h"

#include <algorithm>
#include <vector>

namespace neogecomp::lastbld2 {

namespace {
    using fight::Byte;
    using fight::SetByte;
    using fight::SetWord;
    using fight::Word;

    constexpr uint32_t kBlocks = 0x10E344, kDrawn = 0x10E3EC, kPauseBits = 0x10EC01, kPaused = 0x10E43C;
    constexpr uint32_t kCameraX = 0x10E572, kCameraY = 0x10E576, kClock = 0x10E594, kClockState = 0x10E596;
    // (the box test, and its routine while boxes are not tested)
    constexpr uint32_t kBoxTest = 0x10E472, kNotTesting = 0x036EA8;
    // (each side's character: a word each, twice; the stage; and the player select's: 1 once a side has its character,
    // and once it has its style)
    constexpr uint32_t kCharacters = 0x10E354, kStage = 0x10E57C, kChosen = 0x107CF0, kStyleChosen = 0x107CF4;
    // (the objects' blocks, a side of each at +40 and its name at +10; the routine that ends one, and an ended one's)
    constexpr uint32_t kObjects = 0x100600, kObjectsEnd = 0x108000, kObjectSpace = 0x200, kEnd = 0x00176A, kEnded = 0x00160A;
    constexpr uint32_t kActions = 0x076134;
    constexpr int kActionsMost = 0x200, kPicturesMost = 0x100, kGround = 202, kMiddle = 400;

    // (the lists are in the first bank)
    uint8_t RomByte(const Board &b, uint32_t at) {
        const size_t place = at < 0x100000 ? at : 0x100000 + (at & 0xFFFFF);
        return b.program[place];
    }
    uint32_t RomWord(const Board &b, uint32_t at) {
        return static_cast<uint32_t>(RomByte(b, at)) << 8 | RomByte(b, at + 1);
    }
    uint32_t RomLong(const Board &b, uint32_t at) {
        return RomWord(b, at) << 16 | RomWord(b, at + 2);
    }
    uint32_t Long(const Board &b, uint32_t at) {
        return static_cast<uint32_t>(Word(b, at) & 0xFFFF) << 16 | static_cast<uint32_t>(Word(b, at + 2) & 0xFFFF);
    }
    void SetLong(Board &b, uint32_t at, uint32_t value) {
        SetWord(b, at, static_cast<uint16_t>(value >> 16));
        SetWord(b, at + 2, static_cast<uint16_t>(value));
    }
    uint32_t Block(const Board &b, int player) {
        return Long(b, kBlocks + 4 * static_cast<uint32_t>(player));
    }

    // --- The actions ---
    struct Picture {
        uint32_t number = 0;
        int time = 1, x = 0, y = 0; // (the frames it is shown for, and how far it is moved)
        bool operator==(const Picture &o) const = default;
    };
    // The bytes of each thing to do, by its number (the routines' own at 02C474 to 02D4E9; 0: none the lists have)
    constexpr uint8_t kLengths[64] = {0,  4,  2,  6,  14, 10, 4,  4,  4,  2,  0,  4,  0,  0,  0,  0,  8,  14, 4,  4, 2, 4,
                                      2,  2,  0,  22, 22, 14, 10, 14, 10, 2,  4,  0,  4,  22, 2,  2,  4,  22, 22, 22, 22, 2,
                                      6,  10, 10, 10, 10, 10, 10, 10, 2,  8,  2,  2,  4,  4,  2,  2,  0,  0,  0,  0};

    // An action's pictures (none: it is not one)
    std::vector<Picture> Read(const Board &b, int character, int action) {
        const uint32_t table = RomLong(b, kActions + 4 * static_cast<uint32_t>(character));
        uint32_t at = table + RomLong(b, table + 4 * static_cast<uint32_t>(action));
        std::vector<Picture> all;
        Picture next;
        int rounds = 0;
        for (int n = 0; n < 0x400 && all.size() < kPicturesMost; n++) {
            if (at < 0x200000 || at >= 0x300000 || (at & 1)) {
                return {};
            }
            const uint32_t word = RomWord(b, at);
            if (word == 0xFFFF) {
                return all;
            }
            if (word < 0x8000) {
                next.number = word & 0xFFF;
                all.push_back(next);
                next.x = next.y = 0;
                at += 2;
                continue;
            }
            const uint32_t what = word >> 8 & 0x3F;
            if (!kLengths[what]) {
                return {};
            }
            if (what == 1) {
                next.time = std::max<int>(word & 0xFF, 1);
            } else if (what == 3) {
                next.x = static_cast<int16_t>(RomWord(b, at + 2));
                next.y = static_cast<int16_t>(RomWord(b, at + 4));
            } else if (what == 0x16) {
                rounds = static_cast<int>(word & 0xFF);
            } else if (what == 0x1F || (what == 0x17 && !rounds)) {
                return all;
            }
            at += kLengths[what];
        }
        return {};
    }

    // Each of a character's actions, found once: several are the same, shown once, and some are nothing to see
    const std::vector<Picture> &Action(const Board &b, int character, int action) {
        static std::vector<std::vector<Picture>> found[32];
        std::vector<std::vector<Picture>> &all = found[character & 31];
        if (all.empty()) {
            all.resize(kActionsMost);
            for (int n = 0; n < kActionsMost; n++) {
                std::vector<Picture> pictures = Read(b, character, n);
                const bool drawn = std::any_of(pictures.begin(), pictures.end(), [](const Picture &p) { return p.number < 0x7FF; });
                if (drawn && std::find(all.begin(), all.begin() + n, pictures) == all.begin() + n) {
                    all[static_cast<size_t>(n)] = std::move(pictures);
                }
            }
        }
        return all[static_cast<size_t>(action)];
    }

    // (a frame for the viewer: its action and its place there, and a bit so that it is never 0)
    constexpr uint32_t FrameOf(int action, uint32_t picture) {
        return 0x80000000u | static_cast<uint32_t>(action) << 8 | picture;
    }
    constexpr int ActionOf(uint32_t frame) {
        return static_cast<int>(frame >> 8 & 0xFFFF);
    }
    const Picture &PictureOf(const Board &b, int character, uint32_t frame) {
        return Action(b, character, ActionOf(frame))[frame & 0xFF];
    }
    uint32_t AnimationAt(const Board &b, int character, int list, int index) {
        const int action = list * 256 + index;
        return action < kActionsMost && !Action(b, character, action).empty() ? FrameOf(action, 0) : 0;
    }
    int FrameTime(const Board &b, int character, uint32_t frame) {
        return PictureOf(b, character, frame).time;
    }
    uint32_t NextFrame(const Board &b, int character, uint32_t frame) {
        return (frame & 0xFF) + 1 < Action(b, character, ActionOf(frame)).size() ? frame + 1 : 0;
    }

    // The game's own pause, the picture put where it draws the fighter from
    void ShowFrame(Board &b, int character, uint32_t frame) {
        const uint8_t bits = Byte(b, kPauseBits);
        const uint32_t at = Block(b, 0);
        if (!frame) {
            // (both at once: with the pause seen to end the task would take away what the game shows meanwhile, 032F6E)
            SetByte(b, kPauseBits, bits & ~0x08);
            SetByte(b, kPaused, 0);
            return;
        }
        SetByte(b, kPauseBits, bits | 0x08);
        SetByte(b, kPaused, 1);
        const Picture &p = PictureOf(b, character, frame);
        SetWord(b, kDrawn, static_cast<uint16_t>(Word(b, at + 0x60)));
        SetWord(b, kDrawn + 2, static_cast<uint16_t>(p.number));
        SetWord(b, kDrawn + 4, 0xFFFF);
        SetByte(b, kDrawn + 7, Byte(b, at + 0x41));
        SetWord(b, at + 0x4A, static_cast<uint16_t>(Byte(b, at + 0x41) ? -p.x : p.x)); // (02C518)
        SetWord(b, at + 0x4C, static_cast<uint16_t>(p.y));
        SetByte(b, at + 0x46, 0);
        SetByte(b, at + 0x47, 0);
        SetLong(b, at + 0x88, 0);
    }

    // The second fighter beside the first (the camera is between the two), stepped by nothing (02BDC2) and pushing
    // nobody; no box tested;
    // nor what the two have made (a slash's light, an after-image: they go by a fighter that no longer moves)
    void Keep(Board &b, bool) {
        const uint32_t one = Block(b, 0), two = Block(b, 1);
        SetByte(b, two + 0xD1, 1);
        // (with +154, which the picture has a fighter out of its place by: which way they turn goes by the two added, 032FC8)
        SetWord(b, two + 0x80, static_cast<uint16_t>(Word(b, one + 0x80) + Word(b, one + 0x154) - Word(b, two + 0x154) + 2));
        SetLong(b, two + 0x88, 0);
        SetByte(b, two + 0xF2, 0);
        SetLong(b, Long(b, kBoxTest), kNotTesting);
        const bool shown = Byte(b, kPaused) != 0;
        for (uint32_t at = kObjects; at < kObjectsEnd; at += kObjectSpace) {
            const uint32_t name = Long(b, at + 0x10);
            if ((name == 0x4F424A20 || name >> 8 == 0x434F2D) && Long(b, at) != kEnded && (Byte(b, at + 0x40) || shown)) { // ("OBJ ", "CO-")
                SetLong(b, at, kEnd);
            }
        }
    }
} // namespace

const model::Description &Model() {
    static const model::Description d = [] {
        model::Description m;
// (19 is Shigen's number again; 17 is Kaede with the hair he has before his power wakes)
        m.characters = {"Kaede", "Moriya", "Yuki", "Okina", "Akari", "Juzoh", "Washizuka", "Mukuro", "Amano", "Lee Rekka", "Zantetsu", "Shigen",
                        "Kagami", "Kojiroh", "Hibiki", "Setsuna", "Kouryu", "Kaede, black hair", "Hagure Hitogata"};
        m.stages = {"Forest by the sea", "Battlefield", "Elephant parade", "Fields at sunset", "Graveyard under the moon", "Waterfall",
                    "Town at night", "Shrine in the rain", "Burnt land", "Burning house"};
        m.lists = 2;
        m.choose = [](Board &b, int character, int stage) {
            // (once both have chosen: the select screen's own pictures follow the cursors until then)
            if (Byte(b, kChosen) && Byte(b, kChosen + 1) && Byte(b, kStyleChosen) && Byte(b, kStyleChosen + 1)) {
                const uint16_t other = character ? 0 : 1;
                for (uint32_t at : {kCharacters, kCharacters + 4}) {
                    SetWord(b, at, static_cast<uint16_t>(character));
                    SetWord(b, at + 2, other);
                }
                SetWord(b, kStage, static_cast<uint16_t>(stage));
            }
        };
        // (the clock counting: the round begun)
        m.ready = [](const Board &b) { return Word(b, kClockState) == 2; };
        m.begin = [](Board &b) {
            SetWord(b, Block(b, 0) + 0x80, kMiddle);
            SetByte(b, Block(b, 0) + 0x41, 1);
            SetWord(b, kCameraX, kMiddle - NeoVideo::kWidth / 2);
        };
        m.keep = Keep;
        m.animationAt = AnimationAt;
        m.frameTime = FrameTime;
        m.nextFrame = NextFrame;
        m.showFrame = ShowFrame;
        // (player 1's sprites are in palettes 60 to 7F, player 2's in 98 to B7; D0 is the shadows', below 50 the stages')
        m.kind = [](uint8_t palette) {
            const bool stage = palette < 0x50 || palette == 0xD0;
            return stage ? NeoVideo::Parts::Stage : palette >= 0x98 && palette < 0xB8 ? NeoVideo::Parts::Neither : NeoVideo::Parts::Model;
        };
        m.anchor = [](const Board &b, int &x, int &y) {
            const uint32_t at = Block(b, 0);
            x = Word(b, at + 0x80) - Word(b, kCameraX);
            y = kGround - Word(b, at + 0x88) + Word(b, kCameraY);
        };
        return m;
    }();
    return d;
}

} // namespace neogecomp::lastbld2
