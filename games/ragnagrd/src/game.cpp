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
#include "../../../runtime/fight.h"
#include "../../../runtime/loaded_wide.h"
#include "../../../runtime/native68k.h"
#include "songs.h"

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

    fight::Facts Facts() {
        fight::Facts f;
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
        return g;
    }();
    return game;
}

} // namespace neogecomp
