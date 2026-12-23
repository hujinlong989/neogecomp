// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// 3 Count Bout (1993, SNK): facts for the fighting toolkit (runtime/fight.h).
//
// Work RAM notes (68000 A5 = 0x108000; found from RAM logs of scripted matches, checked in the game's 68000 code):
//   0x107912, 0x107916 (u16) : the two wrestlers' blocks (in 0x100000-0x103FFF, wherever a block was free), 0 when there are none
//   0x1082CC (u16)           : FFFF until the match is decided; 0x1082CE (u16) then who won it (0 the first, 1 the second)
//   0x1082E8, 0x1082EC (u16) : each side's wrestler, FFFF while it is being chosen
//   0x10A19E (u16)           : the clock, minutes and seconds in BCD
//   0x104988, 0x10498C (u16) : the camera's place, across and down
//   In a block: +00 (u32) the routine it runs, +0A (u8) not 0 = something has met it this frame, +17 (u8) bit 0 = stopped by a
//   hit, +20 +24 +28 (u16) its place (across, depth, height: the ring's floor is 56), +3A (u8) bit 0 = it faces right, bit 1 =
//   upside down, +52 +54 (s16) a shift of its boxes, +84 +88 (u32) its attack's and its body's box, +92 (u8) not 0 = cannot be
//   hit, +A8 (u8) its side, bit 1 set for one the computer plays, +A9 (u8) life
//   0x1073B0, 0x107432       : what attacks and what can be hit this frame (lists of blocks, FFFF at their end), tested by 00C4F4
#include "../../../runtime/fight.h"
#include "../../../runtime/native68k.h"
#include "songs.h"

#include <algorithm>

namespace neogecomp {

namespace {
    constexpr uint32_t kUserMode = 0x10FDAF, kFighters = 0x107912, kUndecided = 0x1082CC, kWinner = 0x1082CE, kChoices = 0x1082E8;
    constexpr uint32_t kClock = 0x10A19E, kCameraX = 0x104988, kCameraY = 0x10498C, kAttackers = 0x1073B0, kTargets = 0x107432;
    // In a block
    constexpr uint32_t kMet = 0x0A, kStopped = 0x17, kX = 0x20, kDepth = 0x24, kHeight = 0x28, kFaces = 0x3A, kShiftX = 0x52, kShiftY = 0x54;
    constexpr uint32_t kAttackBox = 0x84, kBodyBox = 0x88, kSafe = 0x92, kSide = 0xA8, kLife = 0xA9;
    constexpr int kThreeMinutes = 0x300; // (the clock, in decimal digits)
    constexpr int kFull = 0x48, kRing = 56;
    // The line of the picture that depth 0, height 0 is on
    constexpr int kBottom = 240;
    constexpr uint32_t kBoxTest = 0x00C4F4, kStands = 0x025C3E;

    uint32_t Long(const Board &b, uint32_t address) {
        return static_cast<uint32_t>(fight::Word(b, address) & 0xFFFF) << 16 | static_cast<uint32_t>(fight::Word(b, address + 2) & 0xFFFF);
    }
    int RomWord(const Board &b, uint32_t address) {
        return static_cast<int16_t>(b.program[address] << 8 | b.program[address + 1]);
    }
    uint32_t Block(const Board &b, int player) {
        return 0x100000u + static_cast<uint32_t>(fight::Word(b, kFighters + 4u * static_cast<uint32_t>(player)) & 0xFFFF);
    }
    bool IsBlock(uint32_t at) {
        return at > 0x100000 && at < 0x104000 && !(at & 0xFF);
    }

    bool Fighting(const Board &b) {
        if (fight::Byte(b, kUserMode) != 2 || !IsBlock(Block(b, 0)) || !IsBlock(Block(b, 1)) || !fight::GameRunning(b, Block(b, 0))) {
            return false;
        }
        // (the blocks stay from the attract mode's match and from one match to the next: undecided, its clock runs; decided,
        // the clock stays where it stopped until the next match's is set)
        const int clock = fight::Word(b, kClock) & 0xFFFF;
        return (fight::Word(b, kUndecided) & 0xFFFF) == 0xFFFF ? clock != 0 : clock < kThreeMinutes;
    }
    bool Chosen(const Board &b, int p) {
        return (fight::Word(b, kChoices + 4u * static_cast<uint32_t>(p)) & 0xFFFF) != 0xFFFF;
    }
    bool Selecting(const Board &b) {
        return fight::Byte(b, kUserMode) == 2 && !Fighting(b) && (!Chosen(b, 0) || !Chosen(b, 1));
    }

    fight::Act ActOf(const Board &b, int p) {
        const uint32_t at = Block(b, p), does = Long(b, at);
        // (standing and walking)
        if (does >= kStands && does < 0x025D00) {
            return fight::Act::Free;
        }
        // (struck, knocked back, falling, down and getting up)
        if ((fight::Byte(b, at + kStopped) & 1) || (does >= 0x02361E && does < 0x023D00) || (does >= 0x028370 && does < 0x028480) ||
            (does >= 0x02925E && does < 0x029460) || (does >= 0x027300 && does < 0x0276C0) || does == 0x024A6C || does == 0x024DB4) {
            return fight::Act::Hit;
        }
        return fight::Act::Busy;
    }

    // A box as the game's test (00C2DA) takes it: across, in depth and in height, each from and to, by the block's place
    void Add(const Board &b, uint32_t at, uint32_t which, HitBox::Kind kind, int owner, std::vector<HitBox> &out) {
        const uint32_t box = Long(b, at + which);
        if (box < 0x0F4000 || box >= 0x100000) {
            return;
        }
        int x0 = RomWord(b, box) + fight::Word(b, at + kShiftX), x1 = RomWord(b, box + 2) + fight::Word(b, at + kShiftX);
        int y0 = RomWord(b, box + 8) + fight::Word(b, at + kShiftY), y1 = RomWord(b, box + 10) + fight::Word(b, at + kShiftY);
        const uint8_t faces = fight::Byte(b, at + kFaces);
        if (faces & 1) {
            const int t = x0;
            x0 = -x1, x1 = -t;
        }
        if (faces & 2) {
            const int t = y0;
            y0 = -y1, y1 = -t;
        }
        if (x1 <= x0 || y1 <= y0) {
            return;
        }
        const int x = fight::Word(b, at + kX) - fight::Word(b, kCameraX);
        const int y = kBottom + fight::Word(b, kCameraY) - fight::Word(b, at + kDepth) - fight::Word(b, at + kHeight);
        HitBox one{static_cast<float>(x + x0), static_cast<float>(y - y1), static_cast<float>(x + x1 + 1), static_cast<float>(y - y0 + 1), kind};
        one.owner = static_cast<uint8_t>(owner);
        out.push_back(one);
    }
    void Listed(const Board &b, uint32_t list, bool attacks, std::vector<HitBox> &out) {
        for (uint32_t n = 0; n < 60; n++) {
            const uint32_t low = static_cast<uint32_t>(fight::Word(b, list + 2 * n) & 0xFFFF), at = 0x100000u + low;
            if (low == 0xFFFF || !IsBlock(at)) {
                return;
            }
            if (fight::Byte(b, at + kMet) || (!attacks && fight::Byte(b, at + kSafe))) {
                continue;
            }
            const bool fighter = at == Block(b, 0) || at == Block(b, 1);
            const int owner = at == Block(b, 0) ? 0 : at == Block(b, 1) ? 1 : fight::Byte(b, at + kSide) & 1;
            Add(b, at, attacks ? kAttackBox : kBodyBox, attacks ? (fighter ? HitBox::Attack : HitBox::ShotAttack) : (fighter ? HitBox::Hurt : HitBox::ShotHurt),
                owner, out);
        }
    }
    void Boxes(const Board &b, std::vector<HitBox> &out) {
        Listed(b, kTargets, false, out);
        Listed(b, kAttackers, true, out);
    }

    fight::Facts Facts() {
        fight::Facts f;
        f.selectAfterJoin = 760;
        f.selecting = Selecting;
        f.chosen = Chosen;
        // (the game itself keeps 512 pixels of the stage in the sprites, some 80 past each edge of the screen: there is only
        // the view to place, at the stage's ends)
        f.stageAtPicture = true;
        f.boardsWalls = true;
        f.stageColumns = [](Board &b) { b.video.viewLeft = b.video.SettledView(); };
        f.fighting = Fighting;
        // (a match is one fall)
        f.round = [](const Board &) { return 1; };
        f.screenX = [](const Board &b, int p) { return fight::Word(b, Block(b, p) + kX) - fight::Word(b, kCameraX); };
        f.airborne = [](const Board &b, int p) {
            const int height = fight::Word(b, Block(b, p) + kHeight);
            return height != 0 && height != kRing;
        };
        f.facingRight = [](const Board &b, int p) { return (fight::Byte(b, Block(b, p) + kFaces) & 1) != 0; };
        // (a match is won by a count of three, a submission or on time, whatever life is left: the loser's reads as none)
        f.life = [](const Board &b, int p) {
            const int life = IsBlock(Block(b, p)) ? fight::Byte(b, Block(b, p) + kLife) : 0;
            if ((fight::Word(b, kUndecided) & 0xFFFF) == 0xFFFF) {
                return std::max(life, 1);
            }
            return fight::Word(b, kWinner) == p ? std::max(life, 1) : 0;
        };
        f.setLife = [](Board &b, int p, int life) { fight::SetByte(b, Block(b, p) + kLife, static_cast<uint8_t>(life)); };
        f.lifeFull = kFull;
        f.clockValue = [](const Board &b) { return fight::Word(b, kClock) & 0xFFFF; };
        f.holdClock = [](Board &b) {
            if (fight::Word(b, kClock) > 0 && fight::Word(b, kClock) < 0x0300) {
                fight::SetWord(b, kClock, 0x0300);
            }
        };
        f.act = ActOf;
        // (the computer's routines are 02C4FA to 02D700: one that runs any of them stands instead, as a person's does)
        f.givenToPerson = [](Board &b, int p) {
            const uint32_t at = Block(b, p), does = Long(b, at);
            if (!IsBlock(at)) {
                return;
            }
            fight::SetByte(b, at + kSide, static_cast<uint8_t>(p));
            if (does >= 0x02C4FA && does < 0x02D700) {
                fight::SetWord(b, at, static_cast<uint16_t>(kStands >> 16));
                fight::SetWord(b, at + 2, static_cast<uint16_t>(kStands & 0xFFFF));
            }
        };
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::ShotHurt | 1u << HitBox::ShotAttack;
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
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x5B10, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
