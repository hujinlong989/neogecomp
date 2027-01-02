// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Kabuki Klash: its facts for the training mode (runtime/fight.h).
//
// Each address was found in the game's own 68000 code by the routine that uses it, and checked in its RAM as it plays.
//
// Work RAM base (a5) is 108000. Everything that moves is an object of 100 bytes from 100000, taken where one is free: the two
// fighters are found by the pointers at 105094 and 105098, what each has thrown by those at 106F4C to 106F70. In an object:
//   +00              its routine
//   +16, +1E         its place: across, and its height off the ground (words)
//   +24              at the select screen, whose cursor it is
//   +52              what it is doing: bit 15 a move of its own or a hit; 8001 in the air
//   +56              its life (a byte, 64 full); +6E its magic (3C full)
//   +58              1 hit, 2 guarding a hit, 3 held; +5B the hits its attack has left
//   +AF              who plays it: 1 and 2 a person, 3 and 4 the computer
//   +B2              bit 6: its boxes are set
//   +B9              bit 1: turned round (facing left)
//   +D0              its boxes: eight of five bytes, each a kind, then up to, down to, from and to, in steps of two pixels (02FCF4)
// The kinds, by what they do to one another (02FB04, 03001C): 1 the body that pushes, 2 the body that is hit (3 while down), 4
// and 5 a guard, 6 and over an attack.
//   1050DF           0 while a round is fought (but for bit 6: a game against the computer); 1050E8 the rounds of the match decided
//   1060DA           the round's clock, seconds in BCD
//   10602E           the object the stage is drawn from: +16 and +1A its place, taken from every other's
#include "colour_parts.h"
#include "../../../runtime/fight.h"
#include "../../../runtime/native68k.h"
#include "../../../runtime/script_model.h"
#include "ngcd.h"
#include "songs.h"

#include <algorithm>

namespace neogecomp {

namespace {
    constexpr uint32_t kFighters = 0x105094, kStage = 0x10602E, kNotFought = 0x1050DF, kRounds = 0x1050E8, kClock = 0x1060DA;
    // (what each side has out: the pointers its opponent's hit test goes through, 02FE24 and 02FE90)
    constexpr uint32_t kThrown[2][5] = {{0x106F4C, 0x106F54, 0x106F58, 0x106F5C, 0x106F60}, {0x106F50, 0x106F64, 0x106F68, 0x106F6C, 0x106F70}};
    constexpr uint32_t kObjects = 0x100000, kObjectsEnd = 0x105000, kObjectSize = 0x100;
    constexpr uint32_t kPlayerIn = 0x10FDB6, kUserMode = 0x10FDAF;
    // In an object
    constexpr uint32_t kX = 0x16, kLift = 0x1A, kHeight = 0x1E, kCursorOf = 0x24, kDoing = 0x52, kLife = 0x56, kStruck = 0x58, kHitsLeft = 0x5B,
                       kMagic = 0x6E, kPlayedBy = 0xAF, kFlags = 0xB2, kTurned = 0xB9, kBoxes = 0xD0;
    // The select screen's cursor: its routine while it chooses, and those after its choice
    constexpr uint32_t kChoosing = 0x0132AE, kChosen[] = {0x0133A0, 0x0133FE, 0x01346A, 0x0134A2, 0x0134D6};
    constexpr uint32_t kClockRuns = 0x00B9BA;
    constexpr int kLifeFull = 0x64, kMagicFull = 0x3C;
    constexpr float kFloor = 204; // (the ground's line on the screen, the stage at rest)

    uint32_t Long(const Board &b, uint32_t address) {
        return static_cast<uint32_t>(fight::Word(b, address) & 0xFFFF) << 16 | static_cast<uint32_t>(fight::Word(b, address + 2) & 0xFFFF);
    }
    // (the program, as the 68000 sees it: what 200000 shows is a bank)
    int RomWord(const Board &b, uint32_t at) {
        at = at >= 0x200000 ? at - 0x200000 + b.l.bankBase : at;
        return at + 1 < b.program.size() ? b.program[at] << 8 | b.program[at + 1] : 0;
    }
    uint32_t RomLong(const Board &b, uint32_t at) {
        return static_cast<uint32_t>(RomWord(b, at)) << 16 | static_cast<uint32_t>(RomWord(b, at + 2));
    }
    // (an object's address; 0 none)
    uint32_t Pointer(const Board &b, uint32_t address) {
        const uint32_t at = Long(b, address);
        return at >= kObjects && at < 0x108000 ? at : 0;
    }
    uint32_t At(const Board &b, int player) {
        return Pointer(b, kFighters + 4 * static_cast<uint32_t>(player));
    }
    float StageX(const Board &b) {
        const uint32_t stage = Pointer(b, kStage);
        return stage ? static_cast<float>(fight::Word(b, stage + kX)) : 0.0f;
    }
    float StageLift(const Board &b) {
        const uint32_t stage = Pointer(b, kStage);
        return stage ? static_cast<float>(fight::Word(b, stage + kLift)) : 0.0f;
    }

    // How much more of the stage, 640 pixels, the wider picture shows on a side
    int Room(const Board &b, bool right) {
        const int left = -static_cast<int>(StageX(b));
        return std::clamp(right ? 320 - left : left, 0, NeoVideo::kMargin);
    }

    // A fighter is stopped 48 pixels from the picture's sides: D1 is where, as it is about to be tried
    template<bool right> bool WideWall(M68K &c) {
        const auto &b = static_cast<Board &>(c.bus);
        if (fight::WideArena(b)) {
            c.d[1] += static_cast<uint32_t>((right ? Room(b, true) : -Room(b, false)) * 0x10000);
        }
        return false;
    }

    // The stage's 40 columns: a pointer to each from its object, to a count and as many tiles. 21 are shown, each a sprite by
    // itself. There are up to three objects, for a stage's layers or another light, one or the other shown; each has two places
    // by turns, and which of them has the first sprites is each stage's own.
    constexpr int kShown = 21, kColumns = 40;
    uint32_t Column(const Board &b, uint32_t stage, int k) {
        return RomLong(b, Long(b, stage + 0x3E) + static_cast<uint32_t>(k) * 4);
    }
    struct Match {
        int count = 0, from = 0, x = 0, anchor = 0; // the sprites that are its columns; one of those, the tallest: its column and place
    };
    // How the sprites from `first` are the object's columns: as they have them, a frame behind the object
    Match Compare(const Board &b, uint32_t stage, int first) {
        const auto &v = b.video.s.vram;
        Match match;
        int tallest = 0;
        for (int n = first; n < first + kShown; ++n) {
            const int at = ((v[0x8400 + n] >> 7) + 64) % 512 - 64, tall = v[0x8200 + n] & 63;
            if (!tall || at < 0 || at >= 320) {
                continue;
            }
            const int guess = (at - fight::Word(b, stage + kX) + 8) / 16;
            for (int k : {guess, guess - 1, guess + 1}) {
                if (k < 0 || k >= kColumns) {
                    continue;
                }
                const uint32_t data = Column(b, stage, k);
                const int tiles = std::min(RomWord(b, data), 32);
                bool same = tiles != 0;
                for (int i = 0; i < tiles && same; ++i) {
                    same = RomWord(b, data + 2 + static_cast<uint32_t>(i) * 4) == v[n * 64 + i * 2];
                }
                if (same) {
                    match.count++;
                    if (tall > tallest) {
                        tallest = tall;
                        match.from = k, match.x = at, match.anchor = n;
                    }
                    break;
                }
            }
        }
        return match;
    }
    // (how far down a column begins: a word each, as a sprite's height word has it)
    int Lower(const Board &b, uint32_t stage, int k) {
        return RomWord(b, Long(b, stage + 0x36) + static_cast<uint32_t>(k) * 2) >> 7;
    }
    void ColumnsBeyond(Board &b, uint32_t stage, const Match &match) {
        const int top = 0x200 - (b.video.s.vram[0x8200 + match.anchor] >> 7) - Lower(b, stage, match.from);
        // (a sky that is the board's picture and no more, the middle 20 columns, goes on from its other end)
        const auto tilesOf = [&](int k) { return RomWord(b, Column(b, stage, k)); };
        const bool picture = !tilesOf(9) && !tilesOf(30) && tilesOf(10) && tilesOf(29);
        for (int column = 0; column < kColumns; ++column) {
            const int k = picture ? 10 + (column + 10) % 20 : column;
            const int at = match.x + (column - match.from) * 16;
            const uint32_t data = Column(b, stage, k);
            const int tiles = std::min(RomWord(b, data), 32);
            if (tiles == 0 || at <= -NeoVideo::kMargin * 2 - 16 || at >= 320 + NeoVideo::kMargin * 2 || (at >= 0 && at <= 304)) {
                continue;
            }
            NeoVideo::StageColumn made{};
            made.sprite = match.anchor;
            made.x = at;
            made.y = (top + Lower(b, stage, k)) & 511;
            made.rows = tiles;
            for (int i = 0; i < tiles * 2; ++i) {
                made.words[i] = static_cast<uint16_t>(RomWord(b, data + 2 + static_cast<uint32_t>(i) * 2));
            }
            b.video.columns.push_back(made);
        }
    }
    void StageColumns(Board &b) {
        b.video.viewLeft = Room(b, true) - Room(b, false) - NeoVideo::kMargin;
        b.video.columns.clear();
        const uint32_t objects[3] = {Pointer(b, kStage), Pointer(b, kStage + 4), Pointer(b, kStage + 8)};
        if (!objects[0]) {
            b.video.viewLeft = -NeoVideo::kMargin; // (How to play has no stage: the board's picture in the middle)
        }
        for (int first : {1, 1 + kShown, 1 + 2 * kShown, 191, 191 + kShown, 191 + 2 * kShown}) {
            Match best;
            uint32_t of = 0;
            for (uint32_t stage : objects) {
                const Match match = stage ? Compare(b, stage, first) : Match{};
                if (match.count > best.count) {
                    best = match;
                    of = stage;
                }
            }
            if (of) {
                ColumnsBeyond(b, of, best);
            }
        }
    }

    bool Fighting(const Board &b) {
        return fight::Byte(b, kUserMode) == 2 && (fight::Byte(b, kNotFought) & 0xBF) == 0 && At(b, 0) && At(b, 1) && fight::GameRunning(b, At(b, 0));
    }

    // (the cursor of a side: whether its choice is made)
    bool Chosen(const Board &b, int player) {
        for (uint32_t at = kObjects; at < kObjectsEnd; at += kObjectSize) {
            if (fight::Byte(b, at + kCursorOf) != player) {
                continue;
            }
            const uint32_t routine = Long(b, at);
            if (routine == kChoosing) {
                return false;
            }
            for (const uint32_t chosen : kChosen) {
                if (routine == chosen) {
                    return true;
                }
            }
        }
        return At(b, player) != 0;
    }

    void Add(std::vector<HitBox> &out, const Board &b, uint32_t at, int owner, bool thrown) {
        const uint32_t boxes = Long(b, at + kBoxes);
        if (!boxes || !(fight::Byte(b, at + kFlags) & 0x40) || boxes + 40 > b.program.size()) {
            return;
        }
        const float x = static_cast<float>(fight::Word(b, at + kX)) + StageX(b);
        const float y = kFloor - static_cast<float>(fight::Word(b, at + kHeight)) - StageLift(b);
        const bool turned = (fight::Byte(b, at + kTurned) & 2) != 0;
        const auto step = [&b](uint32_t address) { return 2.0f * static_cast<float>(static_cast<int8_t>(b.program[address])); };
        for (uint32_t box = boxes; box < boxes + 40; box += 5) {
            const int kind = b.program[box] & 0x1F;
            if (kind == 0) {
                break;
            }
            if (thrown && kind == 1) {
                continue; // (nothing is pushed by it)
            }
            if (kind >= 6 && !fight::Byte(b, at + kHitsLeft)) {
                continue;
            }
            const float up = step(box + 1), down = step(box + 2), from = step(box + 3), to = step(box + 4);
            HitBox found{turned ? x - to : x + from, y - up, turned ? x - from : x + to, y - down,
                         kind == 1   ? HitBox::Push
                         : kind <= 3 ? (thrown ? HitBox::ShotHurt : HitBox::Hurt)
                         : kind <= 5 ? HitBox::Guard
                                     : (thrown ? HitBox::ShotAttack : HitBox::Attack)};
            found.owner = static_cast<uint8_t>(owner);
            out.push_back(found);
        }
    }

    void Boxes(const Board &b, std::vector<HitBox> &out) {
        for (int p = 0; p < 2; p++) {
            if (const uint32_t at = At(b, p)) {
                Add(out, b, at, p, false);
            }
            for (const uint32_t thrown : kThrown[p]) {
                if (const uint32_t at = Pointer(b, thrown)) {
                    Add(out, b, at, p, true);
                }
            }
        }
    }

    // The model viewer (runtime/model.h). An object's animation is a table of steps of 1A bytes, as 02873E goes through them:
    // 080000 has a table for each character, of 211 animations and mostly as many again, those of a fighter who has lost his
    // weapon (+31 of the object). A step: +01 its time, +02 (bit 15 the last, bit 14 back by the first digit of +04, bit 13 for good), +0C and +12
    // its two pictures (210A7A has each one's address, 070000 its size) and where they go, +18 its boxes
    constexpr uint32_t kAnimations = 0x080000, kPictures = 0x210A7A, kSizes = 0x070000, kStepSize = 0x1A, kNoPicture = 0x1888;
    constexpr int kPerList = 0xD3;
    // The two characters of a match and its stage; what sets the stage as the two are shown one against the other
    constexpr uint32_t kCharacters = 0x1050B8, kStageChosen = 0x10E038, kSetStage = 0x012D54;
    constexpr uint32_t kStepOn = 0x02873E, kDraw = 0x028C28, kMeet = 0x02FF98, kMeetOther = 0x02FFDA;
    constexpr uint32_t kOf = 0x08, kShadow = 0x03599C, kGiver = 0x106F74, kGiverWaits = 0x0362BE;

    struct Step {
        uint32_t at = 0, shown = 0;
        int time = 0;
        bool Same(const Step &o) const { return shown == o.shown; }
    };
    using Shown = model::Shown<Step>;
    uint32_t ScriptOf(const Board &b, int character, int list, int index) {
        const uint32_t table = RomLong(b, kAnimations + 4 * static_cast<uint32_t>(character));
        const auto entry = [&b, table](int n) { return RomLong(b, table + 4 * static_cast<uint32_t>(n)); };
        // (the table goes on to its first steps: the characters without a weapon have the one set)
        const int n = list * kPerList + index;
        const uint32_t script = entry(0) > table + 4 * static_cast<uint32_t>(n) ? entry(n) : 0;
        return script > table && script < table + 0x10000 ? script : 0;
    }
    Shown Expand(const Board &b, int, uint32_t script) {
        Shown s;
        for (uint32_t at = script; s.steps.size() < 0x80; at += kStepSize) {
            const int does = RomWord(b, at + 2);
            const uint32_t pictures = static_cast<uint32_t>(RomWord(b, at + 12)) << 16 | static_cast<uint32_t>(RomWord(b, at + 18));
            if ((pictures >> 16) >= 0x2000 || (pictures & 0xFFFF) >= 0x2000) {
                break; // (no step)
            }
            s.steps.push_back({at, pictures, (RomWord(b, at) & 0xFF) + 1});
            if (does & 0x4000) {
                const int by = RomWord(b, at + 4) >> 12;
                s.round = by ? static_cast<int>(s.steps.size()) - 1 - by : 0;
            }
            if (does & 0xE000) {
                break;
            }
        }
        // (pictures that all hang below where they are, under the screen from the ground: what falls from one in the air)
        if (std::all_of(s.steps.begin(), s.steps.end(), [&b](const Step &step) {
                return static_cast<int16_t>(RomWord(b, kSizes + 8 * (step.shown >> 16) + 2)) <= -0x20 && !(RomWord(b, step.at + 2) & 0x400);
            })) {
            return {};
        }
        // (an animation the fighter has none for: only the picture with nothing in it)
        if (std::all_of(s.steps.begin(), s.steps.end(), [](const Step &step) { return step.shown == kNoPicture << 16; })) {
            return {};
        }
        model::EndIfHeld(s);
        return s;
    }
    using States = model::Scripts<Step, ScriptOf, Expand, 2, kPerList>;

    // What the viewer wants, for the hooks: good only until the frame after the one it was asked in
    struct Wanted {
        uint64_t chosen = 0, viewed = 0; // the frames after which
        int stage = 0, character = 0;
        uint32_t frame = 0;
        bool shadow = false;
    } g_wanted;
    bool SetStage(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (b.frame > g_wanted.chosen) {
            return false;
        }
        fight::SetWord(b, kStageChosen, static_cast<uint16_t>(g_wanted.stage));
        fight::SetByte(b, kCharacters, static_cast<uint8_t>(g_wanted.character));
        Return(c);
        return true;
    }
    // An object's next step (A6 the object): the first fighter's as chosen. Its sound isn't played, and it has no boxes
    bool StepOn(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const uint32_t at = c.a[6] & 0xFFFFFF;
        if (b.frame > g_wanted.viewed || !g_wanted.frame || at != At(b, 0)) {
            return false;
        }
        const uint32_t step = States::StepOf(b, g_wanted.character, g_wanted.frame).at;
        if (step) {
            const auto word = [&b, step](uint32_t n) { return static_cast<uint16_t>(RomWord(b, step + n)); };
            const auto picture = [&b](uint32_t to, uint16_t number) {
                const uint32_t from = RomLong(b, kPictures + 4u * number);
                fight::SetWord(b, to, static_cast<uint16_t>(from >> 16));
                fight::SetWord(b, to + 2, static_cast<uint16_t>(from));
            };
            fight::SetWord(b, at + 0xBE, word(0x02));
            fight::SetWord(b, at + 0xC0, word(0x04));
            fight::SetWord(b, at + 0xC8, word(0x0E));
            fight::SetWord(b, at + 0xCA, word(0x10));
            fight::SetWord(b, at + 0xD8, word(0x14));
            fight::SetWord(b, at + 0xDA, word(0x16));
            picture(at + 0xC4, word(0x0C));
            picture(at + 0xD4, word(0x12));
            fight::SetWord(b, at + 0xCC, static_cast<uint16_t>(RomWord(b, kSizes + 8u * word(0x0C))));
            fight::SetWord(b, at + 0xCE, static_cast<uint16_t>(RomWord(b, kSizes + 8u * word(0x0C) + 2)));
            fight::SetWord(b, at + kBoxes, 0);
            fight::SetWord(b, at + kBoxes + 2, 0);
        }
        Return(c);
        return true;
    }
    // Anything drawn (A6 the object): the second fighter and what is his are not, nor the first's shadow at a larger size, nor
    // his dog, his sparks and the like beside a chosen picture
    bool Draw(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (b.frame > g_wanted.viewed) {
            return false;
        }
        const auto of = [&b](uint32_t at) {
            const auto by = static_cast<uint32_t>(fight::Word(b, at + kOf) & 0xFFFF);
            return by && by < 0x5000 ? 0x100000 + by : 0;
        };
        const uint32_t at = c.a[6] & 0xFFFFFF, by = of(at), before = by ? of(by) : 0, first = At(b, 0), second = At(b, 1);
        const bool shadow = Long(b, at) == kShadow, his = by == first || before == first;
        if (at == second || by == second || before == second || (his && (shadow ? !g_wanted.shadow || by != first : g_wanted.frame != 0))) {
            Return(c);
            return true;
        }
        return false;
    }
    // (no hit and no push between the two)
    bool Meet(M68K &c) {
        if (static_cast<Board &>(c.bus).frame > g_wanted.viewed) {
            return false;
        }
        Return(c);
        return true;
    }
    void ShowFrame(Board &b, int character, uint32_t frame) {
        static int place = 0;
        const uint32_t at = At(b, 0);
        if (!at) {
            return;
        }
        if (frame && !g_wanted.frame) {
            place = fight::Word(b, at + kX);
        }
        if (frame || g_wanted.frame) {
            fight::SetWord(b, at + kX, static_cast<uint16_t>(place));
            fight::SetWord(b, at + kHeight, 0);
        }
        g_wanted.frame = frame;
        g_wanted.character = character;
    }
    void Keep(Board &b, bool shadow) {
        g_wanted.viewed = b.frame + 1;
        g_wanted.shadow = shadow;
        // (what brings the fighters things from above, waiting: its count to the next)
        if (const uint32_t giver = Pointer(b, kGiver); giver && Long(b, giver) == kGiverWaits) {
            fight::SetWord(b, giver + 0x32, 0);
        }
        if (const uint32_t at = At(b, 1)) {
            fight::SetWord(b, at + kX, static_cast<uint16_t>(fight::Word(b, At(b, 0) + kX) + 8));
        }
    }
    const model::Description &Model() {
        static const model::Description d = [] {
            model::Description m;
            m.characters = {"Manjimaru", "Gokuraku", "Tsunade", "Orochimaru", "Yagumo", "Ziria", "Kabuki", "Kinu", "Manto", "Karakuri", "Jyashinsai", "Lucifeller"};
            // (012D6C has each character's; the places' names are the map's, and the last four's owners have none on it)
            m.stages = {"Hida", "Noto", "Tsukuba", "Ooeyama", "Manto's", "Izumo", "Togakushi", "Kyou", "Hakusan", "Jyashinsai's", "Karakuri's", "Lucifeller's"};
            m.choose = [](Board &b, int character, int stage) {
                g_wanted.stage = stage;
                g_wanted.character = character;
                g_wanted.chosen = b.frame + 1;
            };
            m.ready = Fighting;
            m.begin = [](Board &b) {
                g_wanted.frame = 0;
                fight::SetWord(b, At(b, 0) + kX, 0x140);
            };
            m.keep = Keep;
            States::Fill(m);
            m.showFrame = ShowFrame;
            // (10 and on the first fighter's own, 20 the second's; 60 and 8A to 8E are what a blow leaves in the air)
            m.kind = [](uint8_t palette) {
                return (palette >= 0x10 && palette < 0x30) || palette == 0x60 || (palette >= 0x8A && palette <= 0x8E) ? NeoVideo::Parts::Model
                                                                                                                       : NeoVideo::Parts::Stage;
            };
            m.anchor = [](const Board &b, int &x, int &y) {
                x = fight::Word(b, At(b, 0) + kX) + static_cast<int>(StageX(b));
                y = static_cast<int>(kFloor - StageLift(b));
            };
            return m;
        }();
        return d;
    }

    // The characters' colours: 9 to 15 palettes a set, everyone's first ones in a row and then the second ones. Player 1's go to
    // 10 on and player 2's to 20 on. The weapon's (the fourth, or Tsunade's eighth) is the one after it now and then: a glint on it.
    // Jyashinsai's fifth goes through colours of its own all the time
    constexpr int kTsunade = 2, kJyashinsai = 10;
    bool OfSet(const Board &b, int character, int set, int row, uint16_t out[]) {
        constexpr uint8_t kFrom[] = {0x11, 0x1D, 0x2A, 0x38, 0x46, 0x54, 0x63, 0x72, 0x80, 0x89, 0x9F, 0x91};
        constexpr uint8_t kCount[] = {12, 13, 14, 14, 14, 15, 15, 14, 9, 8, 14, 14};
        return row < kCount[character] && !(character == kJyashinsai && row == 4) &&
               colours::InProgram(b, 0x0F5BC0 + 32 * static_cast<uint32_t>(0x9C * set + kFrom[character] + row), out);
    }
    const colours::Description &TheColours() {
        static const colours::Description d = [] {
            colours::Description c;
            c.sets = {"First", "Second"};
            c.palette = OfSet;
            c.also = [](const Board &b, int character, int set, int row, uint16_t out[]) {
                return row == (character == kTsunade ? 7 : 3) && character != kJyashinsai && OfSet(b, character, set, row + 1, out);
            };
            c.firstPalette[0] = 0x10;
            c.firstPalette[1] = 0x20;
            c.parts = [](const Board &b, int character) { return colours::PartsOf(kabukikl::kColourParts, TheColours().rows, b, character); };
            return c;
        }();
        return d;
    }

    fight::Facts Facts() {
        fight::Facts f;
        f.model = &Model();
        f.colours = &TheColours();
        // Its stages in the other games' fights, and theirs in its own (runtime/guest.h)
        static const guest::Stages stages = [] {
            guest::Stages t;
            // (30 to 5F, and a few things of the stages' from 90 on and in 76; the fighters' are 10 to 2F)
            t.scenery = [](int, uint8_t palette) { return (palette >= 0x30 && palette < 0x60) || palette == 0x76 || (palette >= 0x90 && palette < 0xA0); };
            t.fighter = [](int, uint8_t palette) { return palette >= 0x10 && palette < 0x30; };
            t.camera = [](const Board &b, guest::Camera &c) {
                c = {-static_cast<int>(StageX(b)), 0, 320, std::max(0, -static_cast<int>(StageLift(b)))};
            };
            // (the camera is at the middle of the two)
            t.aim = [](Board &b, int x, int) {
                for (int p = 0; p < 2; p++) {
                    fight::SetWord(b, At(b, p) + kX, static_cast<uint16_t>(x + 160 + (p ? 30 : -30)));
                }
            };
            t.floor = static_cast<int>(kFloor);
            t.tunes = {0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2D, 0x32};
            return t;
        }();
        f.stages = &stages;
        f.fighting = Fighting;
        f.selectAfterJoin = 1100; // (its How to play, then the select screen)
        f.selectClock = 0x105371;
        f.selectClockFirst = 1;
        f.chosen = Chosen;
        f.round = [](const Board &b) { return fight::Byte(b, kRounds) + 1; };
        f.screenX = [](const Board &b, int p) { return static_cast<int>(static_cast<float>(fight::Word(b, At(b, p) + kX)) + StageX(b)); };
        f.airborne = [](const Board &b, int p) { return fight::Word(b, At(b, p) + kHeight) > 0; };
        f.facingRight = [](const Board &b, int p) { return !(fight::Byte(b, At(b, p) + kTurned) & 2); };
        // (FF once it is out)
        f.life = [](const Board &b, int p) {
            const int life = fight::Byte(b, At(b, p) + kLife);
            return life > kLifeFull ? 0 : life;
        };
        f.setLife = [](Board &b, int p, int life) { fight::SetByte(b, At(b, p) + kLife, static_cast<uint8_t>(life)); };
        f.lifeFull = kLifeFull;
        f.fillPower = [](Board &b, int p) { fight::SetByte(b, At(b, p) + kMagic, kMagicFull); };
        f.clockValue = [](const Board &b) { return static_cast<int>(fight::Byte(b, kClock)); };
        // (the clock is an object of its own, which gives its seconds to 1060DA: 00B9BA)
        f.holdClock = [](Board &b) {
            for (uint32_t at = kObjects; at < kObjectsEnd; at += kObjectSize) {
                if (Long(b, at) == kClockRuns) {
                    fight::SetWord(b, at + kX, 0x992D);
                }
            }
        };
        f.act = [](const Board &b, int p) {
            const uint32_t at = At(b, p);
            const uint8_t struck = fight::Byte(b, at + kStruck);
            if (struck) {
                return struck == 2 ? fight::Act::Guard : fight::Act::Hit;
            }
            const int doing = fight::Word(b, at + kDoing) & 0xFFFF;
            return (doing & 0x8000) && doing != 0x8001 ? fight::Act::Busy : fight::Act::Free;
        };
        f.givenToPerson = [](Board &b, int p) {
            fight::SetByte(b, kPlayerIn + static_cast<uint32_t>(p), 1);
            if (const uint32_t at = At(b, p)) {
                fight::SetByte(b, at + kPlayedBy, static_cast<uint8_t>(p + 1));
            }
        };
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::Guard | 1u << HitBox::Push | 1u << HitBox::ShotHurt | 1u << HitBox::ShotAttack;
        // (each object's hit test)
        f.stageAtPicture = true;
        f.stageColumns = StageColumns;
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(0x028A10, "wide walls", WideWall<false>);
                AddHook(0x028A2C, "wide walls", WideWall<true>);
                AddHook(0x028A54, "wide walls", WideWall<false>);
                AddHook(0x028A76, "wide walls", WideWall<true>);
                AddHook(0x02FDE8, "boxes tested", fight::BoxesTested);
                AddHook(kSetStage, "stage chosen", SetStage);
                AddHook(kStepOn, "picture chosen", StepOn);
                AddHook(kDraw, "drawn or not", Draw);
                AddHook(kMeet, "nobody met", Meet); // (each by its own name: the translator reads the places from here)
                AddHook(kMeetOther, "nobody met", Meet);
            }
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = fight::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x6B1D, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
