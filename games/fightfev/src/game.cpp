// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Fight Fever: its facts for the training mode (runtime/fight.h).
//
// Each address was found in the game's own 68000 code by the routine that uses it, and checked in its RAM as it plays.
//
//   10C600, 10C700   the fighters, 100 bytes each; from 10C800 twelve objects of the same shape (what is thrown)
//     +00            0 nobody; A and B the two on the select screen; in a fight its character's number, from 1 to A
//     +02, +03       its life (a byte, 78 full) and how much of it is still to be taken, one a frame
//     +0A, +0E       across, and up from the ground (words, 80 to a pixel); +12 how high it has jumped, added to +0E
//     +2F            its side, 1 or 2
//     +49            bit 0: turned the other way
//     +69            2 while the round is fought
//     +6A            what it is doing: 0 stands, 1 walks, 2 attacks, 3 jumps, 5 crouches, 7 guards, A has been hit
//     +6B            on the select screen: not 0 once it has chosen
//     +70            bit 0: nothing touches it
//     +82            its boxes, five of six bytes: 1 where it can be hit or 2 its attack (0: no more), which part, then how
//                    far ahead, half the width, how far up and half the height (pixels; turned with the fighter)
//     +A6, +A8       added to across and up (words, in pixels)
//     +C0            bit 5: guarding
//     +C1            bit 0: free to act
//   108110, 108114   the round's clock (99 to 0, BCD), and the frames to its next second (FFFF outside a round)
//   10811C, 10811D   the rounds each has won
//   108124           bit 2: the life bars are to be drawn again
#include "colour_parts.h"
#include "../../../runtime/fight.h"
#include "../../../runtime/loaded_wide.h"
#include "../../../runtime/native68k.h"
#include "../../../runtime/script_model.h"
#include "songs.h"

#include <algorithm>

namespace neogecomp {

namespace {
    constexpr uint32_t kFighters = 0x10C600, kBlockSize = 0x100, kThrown = 0x10C800, kThrownCount = 12;
    constexpr uint32_t kClock = 0x108110, kToNext = 0x108114, kWon = 0x10811C, kDrawn = 0x108124, kUserMode = 0x10FDAF, kPlayerIn = 0x10FDB6;
    // In a fighter's block
    constexpr uint32_t kLife = 0x02, kToTake = 0x03, kX = 0x0A, kY = 0x0E, kJump = 0x12, kSide = 0x2F, kTurned = 0x49;
    constexpr uint32_t kFights = 0x69, kDoing = 0x6A, kPicked = 0x6B, kUntouched = 0x70, kBoxes = 0x82, kMoreX = 0xA6;
    constexpr uint32_t kMoreY = 0xA8, kHow = 0xC0, kFree = 0xC1;
    constexpr uint32_t kBoxCount = 5, kBoxSize = 6;
    // The program's routine that tests the boxes
    constexpr uint32_t kBoxTest = 0x03F824;
    constexpr int kLifeFull = 0x78, kRoundSeconds = 0x99, kSecond = 0x28, kSelecting = 0x0A, kCharacters = 10;

    uint32_t At(int player) {
        return kFighters + kBlockSize * static_cast<uint32_t>(player);
    }
    int UWord(const Board &b, uint32_t address) {
        return fight::Word(b, address) & 0xFFFF;
    }
    int Signed(const Board &b, uint32_t address) {
        return static_cast<int8_t>(fight::Byte(b, address));
    }

    bool Fighter(const Board &b, int player) {
        const int is = fight::Word(b, At(player));
        return is >= 1 && is <= kCharacters;
    }
    bool Fighting(const Board &b) {
        return fight::Byte(b, kUserMode) == 2 && Fighter(b, 0) && Fighter(b, 1) && fight::Byte(b, At(0) + kFights) == 2 && UWord(b, kToNext) != 0xFFFF;
    }

    // (as the game's own drawing of its boxes, left in the program at 04069A, places them)
    // How far the near plane has scrolled, from its left end; and the routine that sets how fast it does
    constexpr uint32_t kNearPlane = 0x10C400, kScroll = 0x030530;
    int Scrolled(const Board &b) {
        return fight::Byte(b, kNearPlane + 0xC7) * 16 + (UWord(b, kNearPlane + 0xCA) >> 7);
    }

    int ScreenX(const Board &b, uint32_t at) {
        const int x = ((UWord(b, at + kX) + (UWord(b, at + kMoreX) << 7) - 0x400 + 0xD000) & 0xFFFF) >> 7;
        return x >= 416 ? x - 512 : x; // (off to the left)
    }
    int ScreenY(const Board &b, uint32_t at) {
        const int up = (UWord(b, at + kY) + UWord(b, at + kJump) + (UWord(b, at + kMoreY) << 7) + 0x400 + 0x8800) & 0xFFFF;
        return 496 - (up >> 7);
    }

    void Add(std::vector<HitBox> &out, const Board &b, uint32_t at, int side, bool thrown) {
        const int x = ScreenX(b, at), y = ScreenY(b, at);
        for (uint32_t n = 0; n < kBoxCount; n++) {
            const uint32_t box = at + kBoxes + kBoxSize * n;
            const int is = fight::Byte(b, box);
            if (!is) {
                return;
            }
            if (is > 2) {
                continue;
            }
            const int cx = x + Signed(b, box + 2), cy = y - Signed(b, box + 4);
            const int w = fight::Byte(b, box + 3), h = fight::Byte(b, box + 5);
            const HitBox::Kind kind = is == 1 ? HitBox::Hurt : thrown ? HitBox::ShotAttack : HitBox::Attack;
            HitBox found{static_cast<float>(cx - w), static_cast<float>(cy - h), static_cast<float>(cx + w), static_cast<float>(cy + h), kind};
            found.owner = static_cast<uint8_t>(side);
            out.push_back(found);
        }
    }
    void Boxes(const Board &b, std::vector<HitBox> &out) {
        for (int p = 0; p < 2; p++) {
            if (!(fight::Byte(b, At(p) + kUntouched) & 1)) {
                Add(out, b, At(p), p, false);
            }
        }
        for (uint32_t n = 0; n < kThrownCount; n++) {
            const uint32_t at = kThrown + kBlockSize * n;
            if (fight::Word(b, at)) {
                Add(out, b, at, fight::Byte(b, at + kSide) == 2 ? 1 : 0, true);
            }
        }
    }

    // The model viewer (runtime/model.h). An object's animation, as 03023C and 0302B0 go through it: 068034 has each kind's
    // (+48: a character's number and two) last animation in a byte and where its list is in three; an animation is its last
    // step in a byte, another of its own, and for each step a byte of time and three of where it is. A step is a picture, where
    // it goes and a count of tiles, then commands (030344), 0 the last: 1 a box, 6 how far aside. 068000 has each kind's pictures
    constexpr uint32_t kAnimations = 0x068034, kPictures = 0x068000, kAnimate = 0x030000, kDraw = 0x03F028, kPush = 0x01C264, kColumn = 0x030A80;
    // The match about to be set up: its characters (+B0 of their blocks, and of the select screen's cursors), and its stage in D0
    constexpr uint32_t kCharacter = 0xB0, kCursors = 0x10CA00, kSetUp = 0x0223C6, kStageSet = 0x0223EC;
    constexpr uint32_t kStageFirst = 11, kStageEnd = 111; // (the stage's sprites)
    constexpr int kPerList = 0xA0;

    uint32_t Script(const Board &b, uint32_t at) {
        return model::RomLong(b, at) & 0xFFFFFF;
    }
    struct Step {
        uint32_t at = 0, picture = 0; // (its picture from 1)
        int time = 0;
        bool Same(const Step &o) const { return at == o.at; }
    };
    using Shown = model::Shown<Step>;
    uint32_t ScriptOf(const Board &b, int character, int, int index) {
        const uint32_t list = model::RomLong(b, kAnimations + 4 * static_cast<uint32_t>(character + 2));
        return index <= static_cast<int>(list >> 24) ? Script(b, (list & 0xFFFFFF) + 4 * static_cast<uint32_t>(index)) : 0;
    }
    Shown Expand(const Board &b, int, uint32_t script) {
        Shown s;
        for (uint32_t n = 0, last = model::RomWord(b, script) >> 8; n <= last; n++) {
            const uint32_t step = model::RomLong(b, script + 2 + 4 * n), at = step & 0xFFFFFF;
            s.steps.push_back({at, model::RomWord(b, at) + 1, std::max(static_cast<int>(step >> 24), 1)});
        }
        return s;
    }
    using States = model::Scripts<Step, ScriptOf, Expand, 1, kPerList>;

    // What the viewer wants, for the hooks: good only until the frame after the one it was asked in
    struct Wanted {
        uint64_t chosen = 0, viewed = 0; // the frames after which
        int stage = 0, character = 0;
        uint32_t frame = 0;
        bool shadow = false;
    } g_wanted;
    bool SetUp(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (b.frame <= g_wanted.chosen) {
            fight::SetByte(b, At(0) + kCharacter, static_cast<uint8_t>(g_wanted.character));
        }
        return false;
    }
    bool SetStage(M68K &c) {
        if (static_cast<Board &>(c.bus).frame <= g_wanted.chosen) {
            c.d[0] = static_cast<uint32_t>(g_wanted.stage + 1);
        }
        return false;
    }
    // An object's next picture (A6 the object): the first fighter's as chosen, and no boxes
    bool Animate(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const uint32_t at = c.a[6] & 0xFFFFFF;
        if (b.frame > g_wanted.viewed || !g_wanted.frame || at != At(0)) {
            return false;
        }
        const Step step = States::StepOf(b, g_wanted.character, g_wanted.frame);
        if (step.at) {
            const uint32_t entry = Script(b, kPictures + 4 * static_cast<uint32_t>(g_wanted.character + 2)) + 8 * (step.picture - 1);
            const uint32_t tiles = model::RomLong(b, entry) + model::RomWord(b, entry + 6) * model::RomWord(b, step.at + 6);
            fight::SetWord(b, at + 0x44, static_cast<uint16_t>(tiles >> 16));
            fight::SetWord(b, at + 0x46, static_cast<uint16_t>(tiles));
            fight::SetWord(b, at + 0x4E, static_cast<uint16_t>(model::RomWord(b, entry + 4)));
            fight::SetWord(b, at + 0x16, static_cast<uint16_t>(model::RomWord(b, step.at + 2)));
            fight::SetWord(b, at + 0x18, static_cast<uint16_t>(model::RomWord(b, step.at + 4)));
            fight::SetWord(b, at + kMoreX, 0);
            fight::SetWord(b, at + kMoreY, 0);
            fight::SetWord(b, at + kBoxes, 0);
            for (uint32_t command = step.at + 10, n = 0; n < 8; n++) {
                const uint32_t is = model::RomWord(b, command);
                if (is == 6) {
                    fight::SetWord(b, at + kMoreX, static_cast<uint16_t>(model::RomWord(b, command + 2)));
                    fight::SetWord(b, at + kMoreY, static_cast<uint16_t>(model::RomWord(b, command + 4)));
                }
                if (is == 0 || is > 6) {
                    break;
                }
                constexpr uint32_t kLong[] = {0, 8, 4, 4, 4, 4, 6};
                command += kLong[is];
            }
        }
        Return(c);
        return true;
    }
    // The palettes a character's own pictures use, by the table 03F16E gives each tile's in: four from 1E for each, but for the
    // last two, and Kim Hoon has some of Han Baedal's. 1A and 40 to 4F are what a blow throws or leaves
    bool Own(int character, int palette) {
        const int from = character == 8 ? 0x16 : character == 9 ? 0x1A : 0x1E + 4 * character;
        return (palette >= from && palette < from + 4) || palette == 0x1A || (palette >= 0x40 && palette < 0x50) || (character == 6 && palette == 0x1E) ||
               (character >= 8 && palette == 0x22) || (character == 9 && palette == 0x16);
    }
    // An object about to be drawn (A6): the second fighter goes under the screen, and with him his shadow (0C), the first's (0B)
    // at a larger size, and there or without a stage the people of the stage (12) who are in the character's own palettes
    bool Draw(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (b.frame > g_wanted.viewed) {
            return false;
        }
        const uint32_t at = c.a[6] & 0xFFFFFF;
        const int is = fight::Word(b, at);
        bool away = at == At(1) || (at >= kThrown && (is == 0x0C || (is == 0x0B && !g_wanted.shadow)));
        if (at >= kThrown && is == 0x12 && !g_wanted.shadow) {
            const uint32_t tiles = static_cast<uint32_t>(UWord(b, at + 0x44)) << 16 | static_cast<uint32_t>(UWord(b, at + 0x46));
            const uint32_t count = (fight::Byte(b, at + 0x4E) + 1u) * (fight::Byte(b, at + 0x4F) + 1u);
            for (uint32_t n = 0; n < count && !away; n++) {
                const auto tile = static_cast<int16_t>(model::RomWord(b, tiles + 2 * n));
                away = Own(g_wanted.character, b.program[static_cast<uint32_t>(0x090000 + tile)]);
            }
        }
        if (away) {
            fight::SetWord(b, at + 0x10, 0x7800);
        }
        return false;
    }
    // The first stage has a few tiles, its empty ones among them, with a dot or two in Han Baedal's palette, which Kim Hoon has too:
    // without the stage behind it, a word like that names the palette of the tiles beside it
    uint16_t Beside(uint32_t how) {
        return static_cast<uint16_t>(how >> 8 == 0x1E ? 0x7F00 | (how & 0xFF) : how);
    }
    // A column of the stage about to be written (A6 its layer, A0 its 32 tiles)
    bool Column(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (b.frame > g_wanted.viewed || g_wanted.shadow) {
            return false;
        }
        const uint32_t at = c.a[6] & 0xFFFFFF, from = c.a[0] & 0xFFFFFF;
        const uint32_t to = ((static_cast<uint32_t>(UWord(b, at + 0x38)) + fight::Byte(b, at + 0xC9)) & 0x1FF) * 64;
        for (uint32_t n = 0; n < 64; n += 2) {
            const uint32_t tile = model::RomWord(b, from + 2 * n), how = model::RomWord(b, from + 2 * n + 2);
            b.video.s.vram[to + n] = static_cast<uint16_t>(tile);
            b.video.s.vram[to + n + 1] = Beside(how);
        }
        Return(c);
        return true;
    }
    bool NoPush(M68K &c) {
        if (static_cast<Board &>(c.bus).frame > g_wanted.viewed) {
            return false;
        }
        Return(c);
        return true;
    }
    void ShowFrame(Board &b, int character, uint32_t frame) {
        static int place = 0;
        if (frame && !g_wanted.frame) {
            place = fight::Word(b, At(0) + kX);
        }
        if (frame || g_wanted.frame) {
            fight::SetWord(b, At(0) + kX, static_cast<uint16_t>(place));
            fight::SetWord(b, At(0) + kJump, 0);
        }
        g_wanted.frame = frame;
        g_wanted.character = character;
    }
    void Keep(Board &b, bool shadow) {
        g_wanted.viewed = b.frame + 1;
        g_wanted.shadow = shadow;
        fight::SetWord(b, At(1) + kX, static_cast<uint16_t>(fight::Word(b, At(0) + kX)));
        // (the columns there from before; the others, as they are written)
        for (uint32_t at = kStageFirst * 64; !shadow && at < kStageEnd * 64; at += 2) {
            b.video.s.vram[at + 1] = Beside(b.video.s.vram[at + 1]);
        }
    }
    const model::Description &Model() {
        static const model::Description d = [] {
            model::Description m;
            m.characters = {"Han Baedal", "Miyuki", "Rophen Heimer", "Golrio", "Nick Commando", "Chintao", "Kim Hoon", "Master Taekuk", "Magic Dunker", "Karate Kenji"};
            // (each its character's, by the same numbers)
            m.stages = {"Han Baedal's", "Miyuki's", "Rophen Heimer's", "Golrio's", "Nick Commando's", "Chintao's", "Kim Hoon's", "Master Taekuk's",
                        "Magic Dunker's", "Karate Kenji's"};
            m.choose = [](Board &b, int character, int stage) {
                g_wanted.character = character;
                g_wanted.stage = stage;
                g_wanted.chosen = b.frame + 1;
                fight::SetByte(b, At(0) + kCharacter, static_cast<uint8_t>(character));
                fight::SetByte(b, kCursors + kCharacter, static_cast<uint8_t>(character));
            };
            m.ready = Fighting;
            m.begin = [](Board &b) {
                g_wanted.frame = 0;
                fight::SetWord(b, At(0) + kX, 0x8400);
            };
            m.keep = Keep;
            States::Fill(m);
            m.showFrame = ShowFrame;
            m.kind = [](uint8_t palette) { return Own(g_wanted.character, palette) ? NeoVideo::Parts::Model : NeoVideo::Parts::Stage; };
            m.anchor = [](const Board &b, int &x, int &y) {
                x = ScreenX(b, At(0));
                y = ScreenY(b, At(0)) + (fight::Word(b, At(0) + kJump) >> 7);
            };
            return m;
        }();
        return d;
    }

    // The characters' colours: everyone's have their own places on the board, a palette for each button (Karate Kenji, whom nobody
    // chooses, has two)
    const colours::Description &TheColours() {
        static const colours::Description d = [] {
            colours::Description c = colours::Standing<fightfev::kColourParts,
            [](uint8_t palette, [[maybe_unused]] int set) { return static_cast<uint8_t>(palette + set); },
            [](uint8_t palette) { return (palette < 0x1C ? 0x0481A0 : 0x048160) + 32u * palette; }>({"A", "B", "C", "D"});
            c.setsOf = [](int character) { return character == 9 ? 2 : 4; };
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
            // (the two planes, then the people and things of the stage; from 161 on the shadows, the fighters and the faces)
            t.scenery = [](int sprite, uint8_t) { return sprite < 161; };
            // (the near plane, 640 wide: the columns gone by on the left (+C7), and how far into the next (+CA))
            t.camera = [](const Board &b, guest::Camera &c) { c = {Scrolled(b), 0, 320, 0}; };
            // (it goes by at most 0.75 pixels a frame, for a fighter who walks at the picture's edge (030530): in place of that
            // this program's own copy is told how fast)
            t.aim = [](Board &b, int x, int) {
                const int speed = std::clamp(x - Scrolled(b), -12, 12) * 128;
                const uint16_t code[] = {0x3B7C, static_cast<uint16_t>(speed), 0x0246, 0x4E75}; // (move.w #speed,$246(a5); rts)
                for (size_t n = 0; n < std::size(code) && kScroll + 2 * n + 1 < b.program.size(); n++) {
                    b.program[kScroll + 2 * n] = static_cast<uint8_t>(code[n] >> 8);
                    b.program[kScroll + 2 * n + 1] = static_cast<uint8_t>(code[n]);
                }
            };
            t.floor = 216;
            t.tunes = {0x21, 0x22, 0x23, 0x24, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35};
            return t;
        }();
        f.stages = &stages;
        // (the stage's two planes, 10C300 the far one and 10C400 the near one: each is two pictures of twenty columns, all
        // loaded into the sprites from its +38)
        f.stageAtPicture = true;
        f.boardsWalls = true;
        f.stageColumns = [](Board &b) {
            fight::Reach reach;
            fight::LoadedPlane(b, UWord(b, 0x10C300 + 0x38), 40, reach);
            fight::LoadedPlane(b, UWord(b, 0x10C400 + 0x38), 40, reach);
            fight::ViewWithin(b, reach);
        };
        f.fighting = Fighting;
        f.selectAfterJoin = 960; // (its How to play, then its modes: the match of two chosen by itself)
        f.joinTogether = true;
        f.selecting = [](const Board &b) { return fight::Word(b, At(0)) == kSelecting && fight::Word(b, At(1)) == kSelecting + 1; };
        f.selectClock = 0x109488;
        f.chosen = [](const Board &b, int p) { return fight::Byte(b, At(p) + kPicked) != 0; };
        f.round = [](const Board &b) { return fight::Byte(b, kWon) + fight::Byte(b, kWon + 1) + 1; };
        f.screenX = [](const Board &b, int p) { return ScreenX(b, At(p)); };
        f.airborne = [](const Board &b, int p) { return fight::Word(b, At(p) + kJump) != 0; };
        f.facingRight = [](const Board &b, int p) { return (fight::Byte(b, At(p) + kTurned) & 1) == 0; };
        f.life = [](const Board &b, int p) { return fight::Byte(b, At(p) + kLife) - fight::Byte(b, At(p) + kToTake); };
        f.setLife = [](Board &b, int p, int life) {
            fight::SetByte(b, At(p) + kLife, static_cast<uint8_t>(life));
            fight::SetByte(b, At(p) + kToTake, 0);
            fight::SetByte(b, kDrawn, fight::Byte(b, kDrawn) | 4);
        };
        f.lifeFull = kLifeFull;
        f.clockValue = [](const Board &b) {
            const int clock = fight::Byte(b, kClock);
            return (clock >> 4) * 10 + (clock & 15);
        };
        f.holdClock = [](Board &b) {
            if (fight::Byte(b, kClock) && UWord(b, kToNext) != 0xFFFF) {
                fight::SetByte(b, kClock, kRoundSeconds);
                fight::SetWord(b, kToNext, kSecond);
            }
        };
        f.act = [](const Board &b, int p) {
            const int how = fight::Byte(b, At(p) + kHow);
            return how & 0x20                              ? fight::Act::Guard
                   : fight::Byte(b, At(p) + kDoing) == 0xA ? fight::Act::Hit
                   : fight::Byte(b, At(p) + kFree) & 1     ? fight::Act::Free
                                                           : fight::Act::Busy;
        };
        f.givenToPerson = [](Board &b, int p) { fight::SetByte(b, kPlayerIn + static_cast<uint32_t>(p), 1); };
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::ShotAttack;
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kBoxTest, "boxes tested", fight::BoxesTested);
                AddHook(kSetUp, "match chosen", SetUp);
                AddHook(kStageSet, "stage chosen", SetStage);
                AddHook(kAnimate, "picture chosen", Animate);
                AddHook(kDraw, "drawn or not", Draw);
                AddHook(kColumn, "column written", Column);
                AddHook(kPush, "nobody pushed", NoPush);
            }
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = fight::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x4FAF, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
