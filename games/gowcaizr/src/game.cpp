// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Voltage Fighter Gowcaizer: its facts for the training mode (runtime/fight.h).
//
// Each address was found in the game's own 68000 code by the routine that uses it, and checked in its RAM as it plays.
//
//   102CD4, 10358A   the fighters, 8B6 bytes each; the first 80 bytes are the fighter, then five more objects of 80 each
//                    (what is thrown):
//     +00            FF nobody
//     +04            what it is doing: 0 stands, 1 and 2 walks, 3 and 5 guards, 4 crouches, 6 jumps
//     +0C, +0E       up from the ground and across the stage (words from 8000; 16 to a pixel)
//     +22            bit 1: facing left
//     +23            bit 0: its attack has hit; bit 7: it has been hit
//     +24            bits 0 and 1: an attack (an object: 1 tested against the fighter, 2 against objects too);
//                    bit 6 of a fighter: free to act, of an object: hits nothing
//     +25            bit 0: half the size
//     +26, +2A       its picture (24 bits) and how far into its list
//     +34            its life (a word, 64 full, below 0 once beaten)
//     +36, +3A       its attack and push boxes, and where it can be hit
//     +66            0 the fighter, else which of its objects
//     +8B4           bit 7: the whole side half the size
//   103160, 103A16   bit 0: the computer plays this side
//   1000A2, 1000A3   2 once player 1 and player 2 has chosen
//   1026C4           the zoom (a word, 100 is full size)
//   1026DA           bit 1: the round is on, bit 0: it is decided
//   101EB2           rounds fought in the match before this one (a word)
//   1062E0, 1062E1   the round's clock: a count of frames, then the seconds
//   103F8E, 103F90   the middle of the picture across, and how far up it is (words from 8000; 64 to a pixel)
// A picture's boxes (numbers into those lists, 0 none): +08 pushes, +09 and +0A where it can be hit, +0B and +0E its
// attack, which counts while +0C is set. A box is eight bytes: width, how far ahead, height, how far down (16 to a pixel).
#include "../../../runtime/fight.h"
#include "../../../runtime/native68k.h"
#include "songs.h"

namespace neogecomp {

namespace {
    constexpr uint32_t kFighters = 0x102CD4, kSideSize = 0x8B6, kObjectSize = 0x80, kObjects = 6;
    constexpr uint32_t kPlays = 0x103160, kChosen = 0x1000A2, kZoom = 0x1026C4, kRoundOn = 0x1026DA, kRoundsBefore = 0x101EB2;
    constexpr uint32_t kSeconds = 0x1062E1, kCameraX = 0x103F8E, kCameraY = 0x103F90, kUserMode = 0x10FDAF, kPlayerIn = 0x10FDB6;
    // In an object's block
    constexpr uint32_t kDoing = 0x04, kY = 0x0C, kX = 0x0E, kFacing = 0x22, kHit = 0x23, kAttacks = 0x24, kSmall = 0x25;
    constexpr uint32_t kPicture = 0x26, kInList = 0x2A, kLife = 0x34, kAttackBoxes = 0x36, kHurtBoxes = 0x3A, kSideSmall = 0x8B4;
    // The program's routine that tests the boxes
    constexpr uint32_t kBoxTest = 0x013A66;
    constexpr int kLifeFull = 0x64, kZero = 0x8000, kGroundOnScreen = 208, kMiddle = 160, kRoundSeconds = 60;

    uint32_t At(int player) {
        return kFighters + kSideSize * static_cast<uint32_t>(player);
    }
    uint8_t Rom(const Board &b, uint32_t address) {
        return address < b.program.size() ? b.program[address] : 0;
    }
    int RomWord(const Board &b, uint32_t address) {
        return static_cast<int16_t>(Rom(b, address) << 8 | Rom(b, address + 1));
    }
    int UWord(const Board &b, uint32_t address) {
        return fight::Word(b, address) & 0xFFFF;
    }
    uint32_t Long(const Board &b, uint32_t address) {
        return static_cast<uint32_t>(UWord(b, address)) << 16 | static_cast<uint32_t>(UWord(b, address + 2));
    }

    bool Fighting(const Board &b) {
        return fight::Byte(b, kUserMode) == 2 && (fight::Byte(b, kRoundOn) & 3) == 2 && fight::GameRunning(b, At(0));
    }

    // Where a place on the stage is in the picture before the zoom
    float ScreenX(const Board &b, float x) {
        return x / 16.0f - static_cast<float>(UWord(b, kCameraX) - kZero) / 64.0f + kMiddle;
    }
    float ScreenY(const Board &b, float down) {
        return kGroundOnScreen + down / 16.0f + static_cast<float>(UWord(b, kCameraY) - kZero) / 64.0f;
    }
    float Scale(const Board &b) {
        return static_cast<float>(UWord(b, kZoom)) / 256.0f;
    }

    // (as 13BB6 and 13FB8 place them)
    void Add(std::vector<HitBox> &out, const Board &b, int side, uint32_t at, uint32_t list, int number, HitBox::Kind kind) {
        if (!number) {
            return;
        }
        const uint32_t box = (Long(b, at + list) & 0xFFFFFF) + 8 * static_cast<uint32_t>(number - 1);
        float size = fight::Byte(b, at + kSmall) & 1 ? 0.5f : 1.0f;
        if (fight::Byte(b, At(side) + kSideSmall) & 0x80) {
            size *= 0.5f;
        }
        const float wide = static_cast<float>(RomWord(b, box)) * size, high = static_cast<float>(RomWord(b, box + 4)) * size;
        float across = static_cast<float>(RomWord(b, box + 2)) * size;
        if (fight::Byte(b, at + kFacing) & 2) {
            across = -(across + wide);
        }
        const float left = across + static_cast<float>(UWord(b, at + kX) - kZero);
        const float top = static_cast<float>(RomWord(b, box + 6)) * size - static_cast<float>(UWord(b, at + kY) - kZero);
        HitBox found{ScreenX(b, left), ScreenY(b, top), ScreenX(b, left + wide), ScreenY(b, top + high), kind};
        found.owner = static_cast<uint8_t>(side);
        out.push_back(found);
    }
    // (as 13A66 goes through them: an attack that has hit is not tested again)
    void Boxes(const Board &b, std::vector<HitBox> &out) {
        for (int side = 0; side < 2; side++) {
            for (uint32_t n = 0; n < kObjects; n++) {
                const uint32_t at = At(side) + kObjectSize * n;
                const uint32_t list = Long(b, at + kPicture) & 0xFFFFFF;
                const int is = fight::Byte(b, at + kAttacks);
                if (fight::Byte(b, at) == 0xFF || !list || (n && ((is & 3) == 0 || (is & 3) == 3 || is & 0x40))) {
                    continue;
                }
                const uint32_t picture = list + static_cast<uint32_t>(fight::Word(b, at + kInList));
                if (n == 0) {
                    Add(out, b, side, at, kAttackBoxes, Rom(b, picture + 8), HitBox::Push);
                    Add(out, b, side, at, kHurtBoxes, Rom(b, picture + 9), HitBox::Hurt);
                    Add(out, b, side, at, kHurtBoxes, Rom(b, picture + 10), HitBox::Hurt);
                }
                if (Rom(b, picture + 12) && !(fight::Byte(b, at + kHit) & 1)) {
                    const HitBox::Kind kind = n ? HitBox::ShotAttack : HitBox::Attack;
                    Add(out, b, side, at, kAttackBoxes, Rom(b, picture + 11), kind);
                    Add(out, b, side, at, kAttackBoxes, Rom(b, picture + 14), kind);
                }
            }
        }
    }

    fight::Facts Facts() {
        fight::Facts f;
        // (the whole stage is loaded into the sprites after 103FA4, as many as 103FA6 says)
        f.stageAtPicture = true;
        f.boardsWalls = true;
        f.stageColumns = [](Board &b) {
            const int first = UWord(b, 0x103FA4) + 1, count = UWord(b, 0x103FA6);
            if (count > 0 && first + count <= 381) {
                b.video.strip = {first, first + count - 1, 377}; // (377 on: the portraits)
            }
        };
        f.fighting = Fighting;
        f.selectAfterJoin = 750; // (its How to play, then the select screen)
        f.chosen = [](const Board &b, int p) { return fight::Byte(b, kChosen + static_cast<uint32_t>(p)) == 2; };
        f.round = [](const Board &b) { return fight::Word(b, kRoundsBefore) + 1; };
        f.screenX = [](const Board &b, int p) {
            const float x = ScreenX(b, static_cast<float>(UWord(b, At(p) + kX) - kZero));
            return static_cast<int>((x - kMiddle) * Scale(b)) + kMiddle;
        };
        f.airborne = [](const Board &b, int p) { return UWord(b, At(p) + kY) > kZero; };
        f.facingRight = [](const Board &b, int p) { return (fight::Byte(b, At(p) + kFacing) & 2) == 0; };
        f.life = [](const Board &b, int p) { return static_cast<int>(static_cast<int16_t>(fight::Word(b, At(p) + kLife))); };
        f.setLife = [](Board &b, int p, int life) { fight::SetWord(b, At(p) + kLife, static_cast<uint16_t>(life)); };
        f.lifeFull = kLifeFull;
        f.clockValue = [](const Board &b) { return static_cast<int>(fight::Byte(b, kSeconds)); };
        f.holdClock = [](Board &b) {
            if (fight::Byte(b, kSeconds)) {
                fight::SetByte(b, kSeconds, kRoundSeconds);
            }
        };
        f.act = [](const Board &b, int p) {
            const int doing = fight::Byte(b, At(p) + kDoing), is = fight::Byte(b, At(p) + kAttacks);
            return doing == 3 || doing == 5                   ? fight::Act::Guard
                   : fight::Byte(b, At(p) + kHit) & 0x80      ? fight::Act::Hit
                   : (is & 3) == 0 && (is & 0xC0 || doing == 6) ? fight::Act::Free
                                                              : fight::Act::Busy;
        };
        f.givenToPerson = [](Board &b, int p) {
            const uint32_t plays = p ? 0x103A16 : kPlays;
            fight::SetByte(b, plays, fight::Byte(b, plays) & 0xFE);
            fight::SetByte(b, kChosen + static_cast<uint32_t>(p), 2);
            fight::SetByte(b, kPlayerIn + static_cast<uint32_t>(p), 1);
        };
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::Push | 1u << HitBox::ShotAttack;
        f.zoom = [](const Board &b, fight::Facts::Zoom &z) {
            if (Scale(b) >= 1.0f || Scale(b) <= 0.0f) {
                return false;
            }
            z.scale = Scale(b);
            z.x = kMiddle;
            z.y = kGroundOnScreen;
            return true;
        };
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kBoxTest, "boxes tested", fight::BoxesTested);
            }
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = fight::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x6A7F, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
