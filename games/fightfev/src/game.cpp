// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Fight Fever: its facts for the training mode (runtime/fight.h).
//
// Each address was found in the game's own 68000 code by the routine that uses it, and checked in its RAM as it plays.
//
//   10C600, 10C700   the fighters, 100 bytes each; from 10C800 twelve objects of the same shape (what is thrown)
//     +00            0 nobody; A on the select screen; 1 and 2 the fighters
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
#include "../../../runtime/fight.h"
#include "../../../runtime/loaded_wide.h"
#include "../../../runtime/native68k.h"
#include "songs.h"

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
    constexpr int kLifeFull = 0x78, kRoundSeconds = 0x99, kSecond = 0x28, kSelecting = 0x0A;

    uint32_t At(int player) {
        return kFighters + kBlockSize * static_cast<uint32_t>(player);
    }
    int UWord(const Board &b, uint32_t address) {
        return fight::Word(b, address) & 0xFFFF;
    }
    int Signed(const Board &b, uint32_t address) {
        return static_cast<int8_t>(fight::Byte(b, address));
    }

    bool Fighting(const Board &b) {
        return fight::Byte(b, kUserMode) == 2 && fight::Word(b, At(0)) == 1 && fight::Word(b, At(1)) == 2 &&
               fight::Byte(b, At(0) + kFights) == 2 && UWord(b, kToNext) != 0xFFFF;
    }

    // (as the game's own drawing of its boxes, left in the program at 04069A, places them)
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

    fight::Facts Facts() {
        fight::Facts f;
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
        f.selecting = [](const Board &b) { return fight::Word(b, At(0)) == kSelecting; };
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
