// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Pulstar (1995, Aicom): facts for the shoot-'em-up toolkit (runtime/shmup.h).
//
// Work RAM notes (found from RAM logs of scripted games, checked in the game's 68000 code):
//   0x10FDAF (u8)       : the BIOS's user mode: 1 = the demonstration, 2 = a game
//   0x101AB4 (u16)      : the stage, 1..9 (0x101ADC, 0x101ADE are the stages of players 1 and 2: the players take turns)
//   0x101320 (u16)      : the stage's group, which the types of its enemies begin with (0x002A12's table makes it from the
//                         stage: stages 2 and 3 are groups 3 and 2)
//   0x101736 (u8)       : the player whose turn it is, 0 or 1
//   0x10132A, 2B (u8)   : ships in reserve, in BCD (0x00B5F8 takes one)
//   0x101A12 (u8)       : FF from the ship's loss until it is back; the box tests leave it alone
//   0x101A0C (u32)      : the ship's object
//   0x101698 (u8)       : the cannon's gauge, filled by tapping the shot and spent by holding the second button (0x00D4AA:
//                         from 0x40 the cannon fires, from 0x80 and 0xC0 at greater strength)
//   0x104554, 0x104594  : the two ships' objects. Every object is 0x40 bytes: +0x00 (u16) what it is (0 = none; the high
//                         byte is its group, 0xFF in one that is no more), +0x03 bit 0 = was hit, bit 7 = cannot be, +0x04,
//                         +0x08 (s16.16) its place down and across (the picture's, down 16 more), +0x1A its life, +0x30, +0x32
//                         (s16) its box's middle from there, down and across; +0x34, +0x36 (s16) its box's half height and
//                         half width.
//   Pools: 0x1045D4 (48), 0x1051D4 (12), 0x1054D4 (2), 0x105554 (9), 0x105794 (6), 0x1059D4 (3), 0x105A54 (1), 0x105A94
//   (1)... = the ship's shots, options and what it holds up: tested against the pool 0x105B14 (40) = enemies, by 0x0045DA
//   (the shots' loop: a shot or enemy with bit 0 or 7 set is not tested). Pools 0x106514 and 0x106D14 (32 each) are the
//   enemies' bullets and effects.
//   The tests of the ship: 0x0046EC = the object in a0 against the ship (and nothing, when 0x101A12 says it cannot be
//   hit); 0x004796 = against what the ship holds up.
//   The ship's own routine is 0x00CAF4: it dies at 0x00CCA4 when its bit 0 is set (0x00CB68) or terrain at its place
//   (0x0053D4) is; 0x1016AD frames of safety after it comes back.
// No bomb stock and no power level showed in the ship's or the game's work RAM (its weapon is a shot, option pods and
// the cannon), so the shoot-'em-ups' Infinite bombs and Max power are left out; Full charge fills the cannon's gauge.
#include "../../../runtime/native68k.h"
#include "../../../runtime/shmup.h"

#include "ngcd.h"
#include "songs.h"

#include <algorithm>
#include <iterator>

namespace neogecomp {

namespace {
    using shmup::Byte;
    using shmup::Long;
    using shmup::SetByte;
    using shmup::SetWord;
    using shmup::SWord;
    using shmup::Word;

    constexpr uint32_t kUserMode = 0x10FDAF;
    constexpr uint32_t kShips[2] = {0x104554, 0x104594};
    constexpr uint32_t kShipNow = 0x101A0C, kShipLost = 0x101A12;
    constexpr uint32_t kStageOf = 0x101AB4;
    constexpr uint32_t kLives = 0x10132A, kPlayerNow = 0x101736;
    constexpr uint32_t kGauge = 0x101698;
    constexpr uint32_t kPlayerSide = 0x1045D4, kEnemies = 0x105B14;
    constexpr uint32_t kObject = 0x40;
    constexpr int kPlayerSideCount = 85, kEnemyCount = 40, kStages = 9;
    constexpr uint64_t kBooted = 350;

    constexpr uint32_t kStageChosenPc = 0x03B2D2; // the stage select's end: d0, d1 = the stages (+1) of players 1 and 2
    constexpr uint32_t kShipHitTestPc = 0x00CB5E; // the ship's test for being hit
    constexpr uint32_t kShipSafePc = 0x00CB7C;    // and where its run goes on if it was not
    constexpr uint32_t kShipWeaponsPc = 0x00D240; // the ship's weapons, each frame it is there
    constexpr uint32_t kTestShipPc = 0x0046EC;    // the object in a0 against the ship

    bool Playing(const Board &b) {
        return b.frame >= kBooted && Byte(b, kUserMode) == 2 && Word(b, kShips[0]) == 8;
    }
    bool InStage(const Board &b) {
        return Playing(b);
    }
    int Stage(const Board &b) {
        const int stage = static_cast<int>(Word(b, kStageOf)) - 1;
        return InStage(b) && stage >= 0 && stage < kStages ? stage : -1;
    }
    // The stage's boss: the one of its type that comes into the picture, or anything of a life no other has (stages 4, 6, 7
    // and 9; found by playing each unharmed until its stage was over, and by what was there last)
    constexpr uint16_t kBosses[kStages] = {0x010B, 0x0310, 0x0204, 0x0419, 0x0504, 0x0607, 0x0701, 0x0A13, 0x0801};
    constexpr uint16_t kBossLife = 4000;
    bool BossOn(const Board &b) {
        const int stage = Stage(b);
        if (stage < 0) {
            return false;
        }
        for (int i = 0; i < kEnemyCount; i++) {
            const uint32_t object = kEnemies + static_cast<uint32_t>(i) * kObject;
            const uint16_t type = Word(b, object);
            if (type == kBosses[stage] || (type != 0 && (type >> 8) != 0xFF && Word(b, object + 0x1A) >= kBossLife && Word(b, object + 0x1A) < 0x8000)) {
                return true;
            }
        }
        return false;
    }

    // The stage chosen: as the game's own select leaves it (the stages of both players)
    bool StageChosen(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        const int stage = shmup::TargetStage(b);
        if (stage > 0 && stage < kStages) {
            c.d[0] = static_cast<uint32_t>(stage + 1);
            c.d[1] = static_cast<uint32_t>(stage + 1);
        }
        return false;
    }
    bool ShipHitTest(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (!shmup::Protected(b) || Byte(b, kUserMode) != 2) {
            return false;
        }
        SetByte(b, c.a[0] + 3, static_cast<uint8_t>(Byte(b, c.a[0] + 3) & ~1));
        c.pc = kShipSafePc;
        return true;
    }
    bool ShipWeapons(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (shmup::FullCharge(b) && Byte(b, kUserMode) == 2) {
            SetByte(b, kGauge, 0xFF);
        }
        return false;
    }

    void InfiniteShips(Board &b) {
        const uint32_t lives = kLives + Byte(b, kPlayerNow) % 2;
        if (Playing(b) && Byte(b, lives) < 2) {
            SetByte(b, lives, 2);
        }
    }

    // An object's box on the screen
    bool BoxOf(const Board &b, uint32_t object, HitBox::Kind kind, HitBox &box) {
        const int y = SWord(b, object + 0x04) + SWord(b, object + 0x30) - 16;
        const int x = SWord(b, object + 0x08) + SWord(b, object + 0x32);
        const int h = SWord(b, object + 0x34), w = SWord(b, object + 0x36);
        // (two things meet when their middles are less than their halves' sum apart)
        if (h <= 0 || w <= 0 || x + w <= 0 || x - w >= 320 || y + h <= 0 || y - h >= 224) {
            return false;
        }
        box = {static_cast<float>(x - w), static_cast<float>(y - h), static_cast<float>(x + w), static_cast<float>(y + h), kind, 2};
        return true;
    }

    // What was tested against the ship in each of the last frames, where it was then (what has hit it is gone when the
    // frame ends), by the frame's number as the board counts it after it
    struct Tested {
        uint64_t frame = 0;
        std::vector<HitBox> boxes;
    } g_tested[4];
    Tested &TestedNow(const Board &b) {
        return g_tested[(b.frame + 1) % std::size(g_tested)];
    }
    // (before each frame: one run again, by run-ahead or online, is tested anew)
    void NothingTested(const Board &b) {
        Tested &t = TestedNow(b);
        t.frame = b.frame + 1;
        t.boxes.clear();
    }
    bool TestShip(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        HitBox box{};
        if (Byte(b, kShipLost) == 0 && BoxOf(b, c.a[0] & 0xFFFFFF, HitBox::Bullet, box)) {
            TestedNow(b).boxes.push_back(box);
        }
        return false;
    }

    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!Playing(b)) {
            return;
        }
        HitBox box{};
        for (int i = 0; i < kEnemyCount; i++) {
            const uint32_t object = kEnemies + static_cast<uint32_t>(i) * kObject;
            if (Word(b, object) != 0 && (Byte(b, object + 3) & 0x80) == 0 && BoxOf(b, object, HitBox::Body, box)) {
                out.push_back(box);
            }
        }
        for (int i = 0; i < kPlayerSideCount; i++) {
            const uint32_t object = kPlayerSide + static_cast<uint32_t>(i) * kObject;
            if (Word(b, object) != 0 && (Byte(b, object + 3) & 0x81) == 0 && BoxOf(b, object, HitBox::Shot, box)) {
                out.push_back(box);
            }
        }
        if (const Tested &t = g_tested[b.frame % std::size(g_tested)]; t.frame == b.frame) {
            out.insert(out.end(), t.boxes.begin(), t.boxes.end());
        }
        const uint32_t ship = Long(b, kShipNow) & 0xFFFFFF;
        if (Byte(b, kShipLost) == 0 && (ship == kShips[0] || ship == kShips[1]) && BoxOf(b, ship, HitBox::Ship, box)) {
            out.push_back(box);
        }
    }

    // A Start through the screens to the game (the first stage's select: its button A)
    int UnseenTo(Board &b, int /*stage*/, bool toBoss) {
        if (b.frame >= (toBoss ? 24000 : 6000)) {
            return -1;
        }
        if (InStage(b)) {
            return !toBoss || BossOn(b) ? -1 : 0;
        }
        if (b.frame < kBooted) {
            return 0;
        }
        const uint64_t t = (b.frame - kBooted) % 60;
        if (Byte(b, kUserMode) != 2) { // (the title and its demonstration: Start)
            return t < 4 ? static_cast<int>(kUnseenStart) : 0;
        }
        return t < 4 ? static_cast<int>(kInButton1) : 0; // (the controls, the select, the stage's story: button A)
    }

    shmup::Facts Facts() {
        shmup::Facts f;
        f.stages = {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6", "Stage 7", "Stage 8", "Stage 9"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kStageChosenPc, "stage chosen", StageChosen);
                AddHook(kShipHitTestPc, "ship hit test", ShipHitTest);
                AddHook(kShipWeaponsPc, "ship's weapons", ShipWeapons);
                AddHook(kTestShipPc, "ship tested", TestShip);
            }
        };
        f.stage = Stage;
        f.inStage = InStage;
        f.bossOn = BossOn;
        f.unseenTo = UnseenTo;
        f.invincible = [](Board &b, bool) { NothingTested(b); };
        f.infiniteShips = InfiniteShips;
        f.fullCharge = true;
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Bullet) | (1u << HitBox::Body) | (1u << HitBox::Shot);
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = shmup::MakeGame(Facts());
        // (SNK's driver, but its songs are commands 0x80 to 0x91 of its type 4 (0x20 to 0x35 are not music: they dim the
        // sound); a song is stopped by the reset the game itself sends before each (03, then 07, in the same frame))
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0x80, 0x92, 0x03, 0};
        g.soundtrack.afterStopCmd = 0x07;
        g.soundtrack.noopCmd = 0x2A;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
