// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Zed Blade (1994, NMK): facts for the shoot-'em-up toolkit (runtime/shmup.h).
//
// Work RAM notes (found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x100200, 0x100000   : player 1's and player 2's ship: +1C (u16) its speed; +28 (u16) ships left, this one too; +2C, +3E
//     (u16) frames it cannot be hit; +2E (u16) bombs, up to 8; +3C (u16) 1 = going down; +40, +42 (u16) its middle, from
//     0x200 across and 0x210 down; +48, +4A (u16) half its box's width and height; +60, +64, +68 (u16) the power of
//     its shot, missiles and rear shot, 0 to 3
//   0x100400             : what the stage's script puts there, 0x56 of 0x100 bytes: +00 (u16) 0 = free, bit 9 = over; +0F (u8)
//     its kind: 0 and 1 can be shot, the rest are items; +38 (u16) what it still takes; +40 to +4A as the ships'
//   0x105980, 0x106580   : player 1's and player 2's shots, 24 of 0x80 bytes each, the same words
//   0x107200             : the enemies' bullets, 48 of 0x80 bytes: +02 (u8) not 0 = a player's bomb or an effect
//   0x109000 (u16)       : bit 15 = a game, not the demo; bits 0 and 1 = player 2 and player 1 are in it
//   0x109020 (u16)       : the stage, 0 to 7
//   0x109024 (u16)       : the frames of the stage
//   0x109048 (u16)       : not 0 = the stage is won, frames until the next
//   0x10904E, 0x109050   : the stage's script (0080B2): frames to its next command, and where that is (0 before
//     a game's first stage; the top byte is not used)
//   0x109078 (u32)       : the script's return addresses, down from 0x10B100
#include "../../../runtime/native68k.h"
#include "../../../runtime/shmup.h"
#include "songs.h"


namespace neogecomp {

namespace {
    using shmup::Byte;
    using shmup::Long;
    using shmup::SetWord;
    using shmup::SWord;
    using shmup::Word;

    constexpr uint32_t kShips[2] = {0x100200, 0x100000}, kShots[2] = {0x105980, 0x106580};
    constexpr uint32_t kLives = 0x28, kSafe = 0x2C, kBombs = 0x2E, kDown = 0x3C, kSafeToo = 0x3E;
    constexpr uint32_t kMiddleX = 0x40, kMiddleY = 0x42, kHalfW = 0x48, kHalfH = 0x4A;
    constexpr uint32_t kPowers[3] = {0x60, 0x64, 0x68};
    constexpr uint32_t kThings = 0x100400, kThingSize = 0x100, kKind = 0x0F, kEndurance = 0x38;
    constexpr int kThingCount = 0x56, kShotCount = 24, kBulletCount = 48;
    constexpr uint32_t kBullets = 0x107200, kSmallSize = 0x80;
    constexpr uint32_t kGame = 0x109000, kStage = 0x109020, kStageFrames = 0x109024, kWon = 0x109048;
    constexpr uint32_t kScriptWait = 0x10904E, kScript = 0x109050, kScriptStack = 0x109078, kScriptStackTop = 0x10B100;
    constexpr uint32_t kBiosMode = 0x10FDAF;
    constexpr uint64_t kBooted = 300;
    constexpr int kStages = 8;
    // Where each stage's script calls its boss (the warning's music; the last stage has none, so where the boss comes)
    constexpr uint32_t kBossAt[kStages] = {0x02852E, 0x028C20, 0x029796, 0x029EA8, 0x02AA9C, 0x02AF12, 0x02B6B0, 0x02BB7E};

    constexpr uint32_t kFirstStagePc = 0x00C338; // a new game: the stage has just been cleared
    constexpr uint32_t kScriptPc = 0x008118;     // once a frame of a stage: the script
    constexpr uint16_t kBossFrame = 420; // (the stage's name gone)
    constexpr uint32_t kHitPc = 0x0078A6, kHitDonePc = 0x0079D0; // the ship in a5 is hit

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 && (Word(b, kGame) & 0x8000) != 0;
    }
    bool Playing(const Board &b, int side) {
        return InGame(b) && (Word(b, kGame) & (side == 0 ? 2 : 1)) != 0;
    }
    bool InStage(const Board &b) {
        return (Playing(b, 0) || Playing(b, 1)) && Long(b, kScript) != 0 && Word(b, kStageFrames) != 0 && Word(b, kWon) == 0;
    }
    int Stage(const Board &b) {
        const int stage = Word(b, kStage);
        return InStage(b) && stage < kStages ? stage : -1;
    }
    // Where the script is in the stage's own list (from inside one it calls: where it goes back to)
    uint32_t ScriptAt(const Board &b) {
        return (Long(b, kScriptStack) < kScriptStackTop ? Long(b, kScriptStackTop - 4) : Long(b, kScript)) & 0xFFFFFF;
    }
    bool BossOn(const Board &b) {
        const int stage = Stage(b);
        return stage >= 0 && ScriptAt(b) > kBossAt[stage];
    }

    bool FirstStage(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = shmup::TargetStage(b);
        if (stage > 0 && stage < kStages) {
            SetWord(b, kStage, static_cast<uint16_t>(stage));
        }
        return false;
    }
    // Straight to the boss: the stage's script goes on from the boss's place in it, once the stage has come up
    bool ScriptStep(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = Stage(b);
        if (shmup::ToBoss(b) && stage >= 0 && Word(b, kStageFrames) == kBossFrame && ScriptAt(b) < kBossAt[stage]) {
            SetWord(b, kScript, static_cast<uint16_t>(kBossAt[stage] >> 16));
            SetWord(b, kScript + 2, static_cast<uint16_t>(kBossAt[stage]));
            SetWord(b, kScriptStack, static_cast<uint16_t>(kScriptStackTop >> 16));
            SetWord(b, kScriptStack + 2, static_cast<uint16_t>(kScriptStackTop));
            SetWord(b, kScriptWait, 1);
        }
        return false;
    }
    bool ShipHit(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        if (!shmup::Protected(b) || !InGame(b)) {
            return false;
        }
        c.pc = kHitDonePc;
        return true;
    }

    template <typename F> void EachShip(Board &b, F f) {
        for (int side = 0; side < 2; side++) {
            const uint32_t ship = kShips[side];
            if (Playing(b, side) && InStage(b) && Word(b, ship + kLives) != 0) {
                f(ship);
            }
        }
    }
    void InfiniteShips(Board &b) {
        EachShip(b, [&](uint32_t ship) {
            if (Word(b, ship + kLives) < 3) {
                SetWord(b, ship + kLives, 3);
            }
        });
    }
    void InfiniteBombs(Board &b) {
        EachShip(b, [&](uint32_t ship) {
            if (Word(b, ship + kBombs) < 3) {
                SetWord(b, ship + kBombs, 3);
            }
        });
    }
    void MaxPower(Board &b) {
        EachShip(b, [&](uint32_t ship) {
            for (const uint32_t power : kPowers) {
                SetWord(b, ship + power, 3);
            }
        });
    }

    void Add(const Board &b, std::vector<HitBox> &out, uint32_t object, HitBox::Kind kind) {
        const int x = SWord(b, object + kMiddleX) - 0x200, y = SWord(b, object + kMiddleY) - 0x210;
        const int w = Word(b, object + kHalfW) & 0x7FFF, h = Word(b, object + kHalfH) & 0x7FFF;
        if (w == 0 || h == 0 || w > 0x200 || h > 0x200 || x + w <= 0 || x - w >= 320 || y + h <= 0 || y - h >= 224) {
            return;
        }
        out.push_back({static_cast<float>(x - w), static_cast<float>(y - h), static_cast<float>(x + w), static_cast<float>(y + h),
                       kind, 2});
    }
    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InStage(b)) {
            return;
        }
        for (uint32_t n = 0; n < kThingCount; n++) {
            const uint32_t thing = kThings + n * kThingSize;
            if (Word(b, thing) == 0 || (Byte(b, thing) & 2) != 0) {
                continue;
            }
            const uint8_t kind = Byte(b, thing + kKind) & 0x0F;
            if (kind >= 2) { // (an item: any ship within 0x14 of its middle takes it)
                const int x = SWord(b, thing + kMiddleX) - 0x200, y = SWord(b, thing + kMiddleY) - 0x210;
                if (x > 0 && x < 320 && y > 0 && y < 224) {
                    out.push_back({static_cast<float>(x - 10), static_cast<float>(y - 10), static_cast<float>(x + 10),
                                   static_cast<float>(y + 10), HitBox::Pickup, 2});
                }
                continue;
            }
            Add(b, out, thing, (Word(b, thing + kHalfW) & 0x8000) != 0 ? HitBox::Ground : HitBox::Body);
        }
        for (uint32_t n = 0; n < kBulletCount; n++) {
            const uint32_t bullet = kBullets + n * kSmallSize;
            if (Word(b, bullet) != 0 && Byte(b, bullet + 2) == 0) {
                Add(b, out, bullet, HitBox::Bullet);
            }
        }
        for (int side = 0; side < 2; side++) {
            const uint32_t ship = kShips[side];
            if (!Playing(b, side)) {
                continue;
            }
            for (uint32_t n = 0; n < kShotCount; n++) {
                const uint32_t shot = kShots[side] + n * kSmallSize;
                if (Word(b, shot) != 0 && (Byte(b, shot) & 2) == 0) {
                    Add(b, out, shot, HitBox::Shot);
                }
            }
            if ((Word(b, ship + kSafe) | Word(b, ship + kSafeToo) | Word(b, ship + kDown)) == 0) {
                Add(b, out, ship, HitBox::Ship);
            }
        }
    }

    // A coin, Start and the pilot; the script's hook sees to the boss
    int UnseenTo(Board &b, int stage, bool toBoss) {
        if (b.frame >= (toBoss ? 8000u : 5000u)) {
            return -1;
        }
        if (Stage(b) == stage) {
            if (!toBoss || BossOn(b)) {
                return -1;
            }
            return 0;
        }
        if (b.frame < kBooted) {
            return 0;
        }
        const uint64_t t = (b.frame - kBooted) % 40;
        if (!Playing(b, 0)) {
            return t < 4 ? kUnseenCoin : t >= 16 && t < 20 ? kUnseenStart : 0;
        }
        return t % 20 < 4 ? static_cast<int>(kInButton1) : 0;
    }

    shmup::Facts Facts() {
        shmup::Facts f;
        f.stages = {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6", "Stage 7", "Stage 8"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kFirstStagePc, "a new game's first stage", FirstStage);
                AddHook(kScriptPc, "stage's script", ScriptStep);
                AddHook(kHitPc, "ship hit", ShipHit);
            }
        };
        f.stage = Stage;
        f.inStage = InStage;
        f.bossOn = BossOn;
        f.unseenTo = UnseenTo;
        f.invincible = [](Board &, bool) {}; // (the hook of the ship hit does it)
        f.infiniteShips = InfiniteShips;
        f.infiniteBombs = InfiniteBombs;
        f.maxPower = MaxPower;
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Bullet) | (1u << HitBox::Body) | (1u << HitBox::Shot) |
                     (1u << HitBox::Pickup) | (1u << HitBox::Ground);
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = shmup::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x694A, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
