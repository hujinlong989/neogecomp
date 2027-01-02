// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Ragnagard: its facts for the training mode (runtime/fight.h).
//
// Each address was found in the game's own 68000 code by the routine that uses it, and checked in its RAM as it plays.
//
//   10901C, 1092F4   the fighters, 2D8 bytes each:
//     +00            its object (a long)
//     +30, +34       across the stage and up from the ground (words, in pixels)
//     +6C            its life (a word, FF full)
//     +7B            its power gauge as shown (a byte, 40 full); +82 its count (a word, 80 full); +88 which power it has
//                    now (0 none) and +86 how long it lasts (a word, from 280)
//     +7F            1 while it takes no orders (before "Fight!", beaten)
//     +D7            1: nothing hits it
//     +EA            what it is doing: 00 stands, 10 walks, 20 crouches, 30 guards, 40 jumps, 60 attacks, from 90 hit
//     +132           its part in the hits (12 bytes): +08 and +09 the attack that last hit it, +0B hits nothing
//     +142           1: facing left
//   109632, 1096F2   what takes part in the hits, player 1's and player 2's, sixteen of 12 bytes each: the object, its
//                    part in the hits (longs)
//   In an object: +10 there is one, +24 the list of boxes (a long), +38 its picture's place in it (a word, from 1), +39
//   and +3B which attack it is, +56 and +58 across and up (words)
//   109006, 109008   the picture's place on the stage, across and up
//   1099F4           the seconds on the round's clock
//   108A30, 108A31   the rounds each side has won
//   108A3D           how the round ended (0 while it is fought)
//   102890           what the game is running: 80 names of eight letters, 12 bytes apart; "selpl1c" and "selpl2c" are
//                    each player's cursor at the select screen, gone once the player has chosen
// A box is four bytes: bit 7 the last, else its kind (1C5A4: 00 to 0F an attack, 14 to 1A where it can be hit, 1B
// pushes); sixteenths of its width and of its height; how far ahead; how far up. In fours, and in eights for the sizes.
#include "colour_parts.h"
#include "../../../runtime/fight.h"
#include "../../../runtime/loaded_wide.h"
#include "../../../runtime/native68k.h"
#include "../../../runtime/script_model.h"
#include "ngcd.h"
#include "songs.h"

#include <algorithm>

namespace neogecomp {

namespace {
    constexpr uint32_t kFighters = 0x10901C, kSideSize = 0x2D8, kTaking = 0x109632, kTakingSize = 0xC0, kTakingCount = 16;
    constexpr uint32_t kCameraX = 0x109006, kCameraY = 0x109008, kSeconds = 0x1099F4, kWon = 0x108A30, kEnded = 0x108A3D;
    constexpr uint32_t kRunning = 0x102890, kRunningCount = 80, kPerson = 0x108A22, kBothPeople = 0x108A32, kJoined = 0x10003C;
    constexpr uint32_t kUserMode = 0x10FDAF, kPlayerIn = 0x10FDB6;
    // In a fighter's block
    constexpr uint32_t kX = 0x30, kY = 0x34, kLife = 0x6C, kPower = 0x7B, kPowerCount = 0x82, kPowerLeft = 0x86, kPowered = 0x88, kNoOrders = 0x7F, kDoing = 0xEA, kFacing = 0x142;
    // In an object
    constexpr uint32_t kThere = 0x10, kBoxList = 0x24, kPicture = 0x38, kAttackId = 0x39, kAttackIdToo = 0x3B, kObjectX = 0x56, kObjectY = 0x58;
    // The program's routine that tests the boxes, and its clock: a fifth of a second's step, and the wait after it
    constexpr uint32_t kBoxTest = 0x01C4BC;
    constexpr uint32_t kClockStep = 0x033B12;
    constexpr uint32_t kClockWait = 0x033B50;
    // Its life bars' step towards the fighters' lives
    constexpr uint32_t kBarStep = 0x0333B0;
    constexpr int kLifeFull = 0xFF, kGroundOnScreen = 208;

    uint64_t g_held = 0; // the frame the clock was last asked to stand still

    uint32_t At(int player) {
        return kFighters + kSideSize * static_cast<uint32_t>(player);
    }
    uint8_t Rom(const Board &b, uint32_t address) {
        return address < b.program.size() ? b.program[address] : 0;
    }
    uint32_t Long(const Board &b, uint32_t address) {
        return static_cast<uint32_t>(fight::Word(b, address) & 0xFFFF) << 16 | static_cast<uint32_t>(fight::Word(b, address + 2) & 0xFFFF);
    }
    // Whether the game is running something of this name
    bool Running(const Board &b, const char *name) {
        for (uint32_t n = 0; n < kRunningCount; n++) {
            size_t i = 0;
            while (name[i] && fight::Byte(b, kRunning + 12 * n + static_cast<uint32_t>(i)) == static_cast<uint8_t>(name[i])) {
                i++;
            }
            if (!name[i]) {
                return true;
            }
        }
        return false;
    }

    // The columns of an object's picture, as the game's drawing finds them (0046B0): +18 the bank of pictures, +10 which of
    // them (six bytes each: where it is drawn from, then where its columns, its rows and its tiles are)
    int PlaneColumns(const Board &b, uint32_t object) {
        const auto pointer = [&](uint32_t at) {
            const uint32_t to = static_cast<uint32_t>(Rom(b, at) << 24 | Rom(b, at + 1) << 16 | Rom(b, at + 2) << 8 | Rom(b, at + 3)) & 0x2FFFFE;
            return to < 0x200000 ? to : to - 0x100000; // (its second half, at 200000)
        };
        const uint32_t pictures = pointer(0x07B000 + 4u * fight::Byte(b, object + 0x18));
        const int which = fight::Word(b, object + 0x10);
        return which < 1 ? 0 : Rom(b, pointer(pictures + 6u * static_cast<uint32_t>(which - 1) + 2));
    }

    bool Fighting(const Board &b) {
        return fight::Byte(b, kUserMode) == 2 && !fight::Byte(b, kEnded) && !fight::Byte(b, At(0) + kNoOrders) &&
               !fight::Byte(b, At(1) + kNoOrders) && fight::Byte(b, kSeconds) && fight::GameRunning(b, At(0));
    }

    // (as 1C5DE goes through them: 1CA48 places a box)
    void AddAll(std::vector<HitBox> &out, const Board &b, int side, int n) {
        const uint32_t entry = kTaking + kTakingSize * static_cast<uint32_t>(side) + 12 * static_cast<uint32_t>(n);
        const uint32_t at = Long(b, entry), hits = Long(b, entry + 4);
        if ((at >> 16) != 0x10 || (hits >> 16) != 0x10 || !fight::Word(b, at + kThere) || !fight::Word(b, at + kPicture)) {
            return;
        }
        const bool left = fight::Byte(b, hits + 0x10) & 1;
        // (one attack hits once: the other fighter keeps which it was)
        const uint32_t other = At(1 - side) + 0x132;
        const bool hasHit = fight::Byte(b, hits + 0x0B) || (fight::Byte(b, at + kAttackIdToo) == fight::Byte(b, other + 9) &&
                                                            fight::Byte(b, at + kAttackId) == fight::Byte(b, other + 8));
        uint32_t box = Long(b, at + kBoxList) + 4 * (static_cast<uint32_t>(fight::Word(b, at + kPicture) & 0xFFFF) - 1);
        for (int i = 0; i < 16; i++, box += 4) {
            const int is = Rom(b, box) & 0x7F, sizes = Rom(b, box + 1), ahead = Rom(b, box + 2), up = Rom(b, box + 3);
            const int wide = (sizes >> 4) * 8 + (ahead & 0x80), high = (sizes & 15) * 8 + (up & 0x80);
            const int from = static_cast<int8_t>(ahead << 1) / 2 * 4, top = static_cast<int8_t>(up << 1) / 2 * 4;
            const float x = static_cast<float>(fight::Word(b, at + kObjectX) - fight::Word(b, kCameraX) + (left ? -from - wide : from));
            const float y = static_cast<float>(kGroundOnScreen + fight::Word(b, kCameraY) - fight::Word(b, at + kObjectY) - top);
            HitBox found{x, y, x + static_cast<float>(wide), y + static_cast<float>(high), HitBox::Hurt};
            found.owner = static_cast<uint8_t>(side);
            if (is < 0x10 && !hasHit) {
                found.kind = n ? HitBox::ShotAttack : HitBox::Attack;
                out.push_back(found);
            } else if (n == 0 && is >= 0x14 && is <= 0x1A) {
                out.push_back(found);
            } else if (n == 0 && is == 0x1B) {
                found.kind = HitBox::Push;
                out.push_back(found);
            }
            if (Rom(b, box) & 0x80) {
                break;
            }
        }
    }
    void Boxes(const Board &b, std::vector<HitBox> &out) {
        for (int side = 0; side < 2; side++) {
            for (uint32_t n = 0; n < kTakingCount; n++) {
                AddAll(out, b, side, static_cast<int>(n));
            }
        }
    }

    // The clock stands still: its task waits a frame and comes back to the same step
    bool ClockStep(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (!g_held || b.frame > g_held + 2 || b.frame + 2 < g_held) {
            return false;
        }
        fight::SetWord(b, c.a[6] + 0x24, 0);
        fight::SetWord(b, c.a[6] + 0x26, 4);
        c.pc = kClockWait;
        return true;
    }

    // The bars only go down until they match, and on past nothing over the rest of the game once a life has gone up (a
    // refill): the bar goes up with it
    bool BarStep(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        for (int p = 0; p < 2; p++) {
            const uint32_t shown = c.a[6] + 0x26 + 2 * static_cast<uint32_t>(p);
            const int full = ((fight::Word(b, At(p) + kLife) & 0xFFFF) + 1) * 0x60 >> 8;
            if (fight::Word(b, shown) < full) {
                fight::SetWord(b, shown, static_cast<uint16_t>(full));
            }
        }
        return false;
    }

    // The model viewer (runtime/model.h). An object's animation is a script, as 0011E0 goes through them: 035F04 has each
    // character's record, there (+02) where its steps start and (+0E) a list of words, where each script is from there (in
    // words). A step is its picture and time in a word (bit 14), or those and its boxes in two; else (bit 15) a command: FF the
    // end, 8 a jump, 9 a loop, A0 a list of its hits, B a sound
    constexpr uint32_t kRecords = 0x035F04, kAnimate = 0x0011E0, kWhose = 0x18;
    // What the select screen's cursors are on and what was chosen, player 1's; the stage, and the last of what sets it
    constexpr uint32_t kCursor = 0x108D4C, kChosen = 0x108A1A, kStage = 0x108A16, kStageSet = 0x00D270;
    constexpr int kPerList = 0x200;
    constexpr uint32_t kNoPush = 0x60; // (in a fighter's block)

    uint32_t RomWord(const Board &b, uint32_t at) {
        return static_cast<uint32_t>(Rom(b, at) << 8 | Rom(b, at + 1));
    }
    uint32_t RomLong(const Board &b, uint32_t at) {
        return RomWord(b, at) << 16 | RomWord(b, at + 2);
    }
    struct Step {
        uint32_t shown = 0; // (its picture, from 1, and its boxes)
        int time = 0;
        bool Same(const Step &o) const { return shown >> 16 == o.shown >> 16; }
    };
    using Shown = model::Shown<Step>;
    uint32_t ScriptOf(const Board &b, int character, int, int index) {
        const uint32_t record = RomLong(b, kRecords + 4 * static_cast<uint32_t>(character)), steps = RomLong(b, record + 2);
        const uint32_t entry = record + 14 + 2 * static_cast<uint32_t>(index); // (the list goes on to the steps)
        return entry < steps ? steps + 2 * RomWord(b, entry) : 0;
    }
    Shown Expand(const Board &b, int, uint32_t at) {
        Shown s;
        for (int read = 0; read < 0x200 && s.steps.size() < 0x80; read++) {
            const uint32_t w = RomWord(b, at), is = w >> 12;
            if (is < 8) {
                const bool brief = (w & 0x4000) != 0;
                const uint32_t more = brief ? 0 : RomWord(b, at + 2);
                const uint32_t time = brief ? w >> 10 & 15 : (w >> 10 & 3) << 4 | more >> 12;
                s.steps.push_back({((w & 0x3FF) + 1) << 16 | (more & 0xFFF), static_cast<int>(time) + 1});
                at += brief ? 2 : 4;
            } else if (is == 8) {
                const int by = static_cast<int>(w & 0xFFF) - (w & 0x800 ? 0x1000 : 0);
                if (by <= 0) {
                    break;
                }
                at += 2 * static_cast<uint32_t>(by);
            } else if (is == 9) {
                at += 4;
            } else if (w >> 8 == 0xA0) {
                at += 2 + 8 * (w & 0xFF);
            } else if (is == 11) {
                at += 2;
            } else {
                break;
            }
        }
        model::EndIfHeld(s);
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
    bool SetStage(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (b.frame <= g_wanted.chosen) {
            fight::SetByte(b, kStage, static_cast<uint8_t>(g_wanted.stage));
        }
        return false;
    }
    // An object's next picture (A4 the object): the first fighter's as chosen, the second's none, so nothing of it is hit or pushes
    bool Animate(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (b.frame > g_wanted.viewed) {
            return false;
        }
        const uint32_t at = c.a[4] & 0xFFFFFF;
        uint32_t shown = 0;
        if (at == (Long(b, At(0)) & 0xFFFFFF) && g_wanted.frame) {
            shown = States::StepOf(b, g_wanted.character, g_wanted.frame).shown;
        } else if (at != (Long(b, At(1)) & 0xFFFFFF) && (!g_wanted.frame || fight::Byte(b, at + kWhose) != g_wanted.character)) {
            return false; // (another of the same character: the twin, out of the way of a chosen picture)
        }
        fight::SetWord(b, at + kThere, static_cast<uint16_t>(shown >> 16));
        fight::SetWord(b, at + kPicture, static_cast<uint16_t>(shown));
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
            fight::SetWord(b, At(0) + kY, 0);
        }
        g_wanted.frame = frame;
        g_wanted.character = character;
    }
    void Keep(Board &b, bool shadow) {
        g_wanted.viewed = b.frame + 1;
        g_wanted.shadow = shadow;
        fight::SetWord(b, At(1) + kX, static_cast<uint16_t>(fight::Word(b, At(0) + kX) + 8));
        fight::SetByte(b, At(1) + kNoPush, 1); // (0175E4 passes it by)
    }
    const model::Description &Model() {
        static const model::Description d = [] {
            model::Description m;
            m.characters = {"Susano", "Benten", "Chichi and Nene", "Gokuu", "Binten", "Syuten-Dozi", "Seena", "Igret", "Behemoth", "Eelis", "Lucifer"};
            // (each stage has its owner's number; 11 is nobody's)
            m.stages = {"Susano's", "Benten's", "Chichi and Nene's", "Gokuu's", "Binten's", "Syuten-Dozi's", "Seena's", "Igret's", "Behemoth's", "Eelis's",
                        "Lucifer's", "Old columns"};
            m.choose = [](Board &b, int character, int stage) {
                fight::SetByte(b, kCursor, static_cast<uint8_t>(character));
                fight::SetByte(b, kChosen, static_cast<uint8_t>(character));
                g_wanted.stage = stage;
                g_wanted.chosen = b.frame + 1;
            };
            m.ready = Fighting;
            m.begin = [](Board &b) {
                g_wanted.frame = 0;
                fight::SetWord(b, At(0) + kX, 0x1E0);
            };
            m.keep = Keep;
            States::Fill(m);
            m.showFrame = ShowFrame;
            // (0E and 0F: the faces by the life bars; 10: the shadows)
            m.kind = [](uint8_t palette) {
                return palette > 0x10 && palette < 0xA0                             ? NeoVideo::Parts::Model
                       : palette < 0x10 || (palette == 0x10 && !g_wanted.shadow) ? NeoVideo::Parts::Neither
                                                                                    : NeoVideo::Parts::Stage;
            };
            m.anchor = [](const Board &b, int &x, int &y) {
                x = fight::Word(b, At(0) + kX) - fight::Word(b, kCameraX);
                y = kGroundOnScreen + fight::Word(b, kCameraY);
            };
            return m;
        }();
        return d;
    }

    // The characters' colours: 19 to 50 palettes a set (of 15 colours: the one that is never seen is left out), a character's two one
    // after the other. Player 1's go to 22 on and player 2's to 59 on
    const colours::Description &TheColours() {
        static const colours::Description d = [] {
            colours::Description c;
            c.sets = {"A", "D"};
            c.palette = [](const Board &b, int character, int set, int row, uint16_t out[]) {
                constexpr uint32_t kFrom[] = {0x63B12, 0x64526, 0x64E4A, 0x6589A, 0x65D0E, 0x666E6, 0x67262, 0x67A5A, 0x68036, 0x688A6, 0x68F72};
                constexpr uint8_t kCount[] = {43, 39, 44, 19, 42, 49, 34, 25, 36, 29, 22};
                constexpr int kTwins = 2; // (one's 22 before the other's in the program, after them on the board)
                const int count = kCount[character], at = character == kTwins ? (row + count / 2) % count : row;
                return row < count && colours::InProgram(b, kFrom[character] + 30 * static_cast<uint32_t>(count * set + at), out);
            };
            c.firstPalette[0] = 0x22;
            c.firstPalette[1] = 0x59;
            c.rows = (uint64_t{1} << 49) - 1;
            c.parts = [](const Board &b, int character) { return colours::PartsOf(ragnagrd::kColourParts, TheColours().rows, b, character); };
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
            // (from A0 on; below them the shadows', the fighters' and the panel's)
            t.scenery = [](int, uint8_t palette) { return palette >= 0xA0; };
            t.fighter = [](int, uint8_t palette) { return palette >= 0x20 && palette < 0xA0; };
            t.camera = [](const Board &b, guest::Camera &c) { c = {fight::Word(b, kCameraX), 0, 384, std::max<int>(0, fight::Word(b, kCameraY))}; };
            // (the camera follows who comes within 48 pixels of the picture's sides)
            t.aim = [](Board &b, int x, int) {
                const guest::Stand at = guest::StandFor(fight::Word(b, kCameraX), x, 48, 272);
                fight::SetWord(b, At(0) + kX, static_cast<uint16_t>(at.one));
                fight::SetWord(b, At(1) + kX, static_cast<uint16_t>(at.two));
            };
            t.floor = kGroundOnScreen;
            t.tunes = {0x21, 0x23, 0x28, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30, 0x31, 0x32};
            return t;
        }();
        f.stages = &stages;
        // (the stage's two planes are the objects at 109A04 and 109A00, each loaded whole into the sprites after its +12)
        f.stageAtPicture = true;
        f.boardsWalls = true;
        f.stageColumns = [](Board &b) {
            fight::Reach reach;
            for (const uint32_t plane : {0x109A04u, 0x109A00u}) {
                const uint32_t at = 0x100000u | (fight::Word(b, plane + 2) & 0xFFFF);
                fight::LoadedPlane(b, fight::Word(b, at + 0x12) + 1, PlaneColumns(b, at), reach);
            }
            std::sort(b.video.layers.begin(), b.video.layers.end(), [](const auto &one, const auto &other) { return one.first < other.first; });
            fight::ViewWithin(b, reach);
            // The fighters' faces, two sprites of two rows each, stay in their frames
            const auto &vram = b.video.s.vram;
            for (int n = 1; n < 380; n++) {
                const int x = vram[0x8400 + n] >> 7;
                const bool face = (vram[0x8200 + n] & 127) == 2 && 512 - (vram[0x8200 + n] >> 7) == 24 && (x == 16 || x == 272) &&
                                  (vram[0x8201 + n] & 64) && !(vram[0x8202 + n] & 64);
                b.video.sceneOffset[n] = face ? b.video.viewLeft + NeoVideo::kMargin : 0;
            }
        };
        f.fighting = Fighting;
        f.selectAfterJoin = 2430; // (its How to play, then the select screen)
        f.selectClock = 0x100731; // (the frames left of its second)
        f.selectClockFirst = 1;
        f.selecting = [](const Board &b) { return Running(b, "selpl1c") || Running(b, "selpl2c"); };
        f.chosen = [](const Board &b, int p) { return !Running(b, p ? "selpl2c" : "selpl1c"); };
        f.round = [](const Board &b) { return fight::Byte(b, kWon) + fight::Byte(b, kWon + 1) + 1; };
        f.screenX = [](const Board &b, int p) { return fight::Word(b, At(p) + kX) - fight::Word(b, kCameraX); };
        f.airborne = [](const Board &b, int p) { return fight::Word(b, At(p) + kY) > 0; };
        f.facingRight = [](const Board &b, int p) { return fight::Byte(b, At(p) + kFacing) == 0; };
        f.life = [](const Board &b, int p) { return static_cast<int>(fight::Word(b, At(p) + kLife)); };
        f.setLife = [](Board &b, int p, int life) { fight::SetWord(b, At(p) + kLife, static_cast<uint16_t>(life)); };
        f.lifeFull = kLifeFull;
        // (full, the three buttons give its power at once; while it lasts, it does not run out)
        f.fillPower = [](Board &b, int p) {
            if (fight::Byte(b, At(p) + kPowered)) {
                fight::SetWord(b, At(p) + kPowerLeft, 0x280);
            } else {
                fight::SetWord(b, At(p) + kPowerCount, 0x80);
                fight::SetByte(b, At(p) + kPower, 0x40);
            }
        };
        f.clockValue = [](const Board &b) { return static_cast<int>(fight::Byte(b, kSeconds)); };
        f.holdClock = [](Board &b) { g_held = b.frame; };
        f.act = [](const Board &b, int p) {
            const int doing = fight::Byte(b, At(p) + kDoing);
            return doing <= 0x20 || doing == 0x40 ? fight::Act::Free
                   : doing == 0x30                ? fight::Act::Guard
                   : doing >= 0x90                ? fight::Act::Hit
                                                  : fight::Act::Busy;
        };
        f.givenToPerson = [](Board &b, int p) {
            fight::SetByte(b, kPerson + static_cast<uint32_t>(p), 1);
            fight::SetByte(b, kJoined + static_cast<uint32_t>(p), 1);
            fight::SetByte(b, kBothPeople, 1);
            fight::SetByte(b, kPlayerIn + static_cast<uint32_t>(p), 1);
        };
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::Push | 1u << HitBox::ShotAttack;
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kBoxTest, "boxes tested", fight::BoxesTested);
                AddHook(kStageSet, "stage chosen", SetStage);
                AddHook(kAnimate, "picture chosen", Animate);
                AddHook(kClockStep, "the clock", ClockStep);
                AddHook(kBarStep, "the life bars", BarStep);
            }
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = fight::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x5F11, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
