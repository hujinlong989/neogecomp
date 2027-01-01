// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Project Z (2026, NASPRICH): facts for the shoot-'em-up toolkit (runtime/shmup.h).
//
// Work RAM notes (from the game's 68000 code, version 1.0, checked in RAM logs of scripted games):
//   0x107754 (u8)  : the mode: 0 Story, 1 Practice, 2 Caravan, 3 Score attack, 4 a recording, 5 Boss rush
//   0x1001B0 (u8)  : the stage, 1 to 7
//   0x109336 / 0x109334 (s16) : the ship's x and y, in 1/16 pixel; every test takes it as the one pixel there
//   0x109332 (u8)  : the ship is there; 0x10932B (s8) : ships in reserve; 0x10932A (u8) : shot power, 0 to 8
//   0x10C476 (u16) : the Z gauge: a Z-Burst from 0x60 on, its second level from 0xE0, its third (full) from 0x180
//   0x10A06B (u8)  : the boss fought (0 none), a stage's middle one too; 0x10954B (u8) : which, 1 the middle one, 2 the last
//   0x10CC50       : enemy bullets, 0x12 bytes each, 0x1000B8 (u8) of them: x, y in 1/16 pixel, +0xC there, +0xE kind
//   0x100E8C       : eight volleys of the ship's shots, 0x36 bytes each: x in pixels, up to six ys in 1/16 pixel, +0x1A
//                    speed, +0x1B there, +0x1C how many, +0x1D which are left (bits), +0x1E kind
//   0x108FAE       : the enemies' boxes the shots are tested against, made each frame, 10 bytes each: x0, x1, y0, y1 in
//                    pixels (both ends in it), the enemy's number; 0x1090EF (u8) of them
//   0x109300 (u8)  : the boss the stage is to go to at once, as 0x10954B has it (Practice's own: 00C968)
//   0x1097A1 (u8)  : the menu's cursor (0 on the game mode page: Story)
// The bosses' bodies are not boxes (045XXX: shapes by their pictures' tiles), and are not drawn.
#include "../../../runtime/native68k.h"
#include "../../../runtime/shmup.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using shmup::Byte;
    using shmup::SetByte;
    using shmup::SetWord;
    using shmup::SWord;
    using shmup::Word;

    constexpr uint32_t kMode = 0x107754, kStage = 0x1001B0;
    constexpr uint32_t kShipX = 0x109336, kShipY = 0x109334, kShipThere = 0x109332, kShips = 0x10932B, kPower = 0x10932A;
    constexpr uint32_t kGauge = 0x10C476;
    constexpr uint32_t kBoss = 0x10A06B, kBossKind = 0x10954B;
    constexpr uint32_t kBullets = 0x10CC50, kBulletCount = 0x1000B8, kVolleys = 0x100E8C;
    constexpr uint32_t kEnemyBoxes = 0x108FAE, kEnemyBoxCount = 0x1090EF;
    constexpr uint32_t kGoingToBoss = 0x109300;
    constexpr uint32_t kMenuCursor = 0x1097A1, kBiosMode = 0x10FDAF;

    // A new game's first stage is about to be written, in d0 (from 1; Practice has its own)
    constexpr uint32_t kFirstStagePc = 0x01AEBE;
    // A stage is about to be set up from its part in d3: 0 its beginning, 1 its middle boss, 2 past it, 3 its last boss
    constexpr uint32_t kStagePartPc = 0x01792C;
    // "The ship is hit", called by every test but the two of the walls, which ask first whether the ship can be hit
    // (and push it out of the wall where it cannot)
    constexpr uint32_t kShipHitPc = 0x00C428;
    constexpr uint32_t kWallPc = 0x019680, kWallSafePc = 0x019FB2, kFloorPc = 0x0196D0, kFloorSafePc = 0x0196DE;

    constexpr uint8_t kStory = 0, kRecording = 4, kFullPower = 8;
    constexpr uint32_t kMiddlePart = 1, kLastPart = 3;
    constexpr uint8_t kMiddleBoss = 1, kLastBoss = 2;
    constexpr uint16_t kFullGauge = 0x180;
    constexpr int kStages = 7;

    bool InStage(const Board &b) {
        return b.l.cartVectors && Byte(b, kBiosMode) == 2 && Byte(b, kMode) != kRecording && Byte(b, kStage) >= 1 &&
               Byte(b, kStage) <= kStages;
    }
    int CurrentStage(const Board &b) {
        return InStage(b) ? Byte(b, kStage) - 1 : -1;
    }
    // The stage ends with no boss (stage 6: its one boss is its middle one), as the game's table of stages has it (00C9BC)
    bool OnlyMiddleBoss(const Board &b) {
        const int stage = Byte(b, kStage);
        return stage >= 1 && stage <= kStages && b.program[0x096CA5u + static_cast<uint32_t>(stage - 1) * 16u] == 0xFF;
    }
    bool BossOn(const Board &b) {
        return InStage(b) && Byte(b, kBoss) != 0 && Byte(b, kBossKind) == (OnlyMiddleBoss(b) ? kMiddleBoss : kLastBoss);
    }

    bool FirstStage(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        const int want = shmup::TargetStage(b);
        if (want >= 0 && want < kStages && Byte(b, kMode) == kStory) {
            c.d[0] = static_cast<uint32_t>(want + 1);
        }
        return false;
    }
    bool StagePart(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        if (shmup::ToBoss(b) && Byte(b, kMode) == kStory) {
            c.d[3] = OnlyMiddleBoss(b) ? kMiddlePart : kLastPart;
        }
        return false;
    }
    bool ShipHit(M68K &c) {
        if (!shmup::Protected(static_cast<Board &>(c.bus))) {
            return false;
        }
        Return(c);
        return true;
    }
    template<uint32_t Safe> bool WallTouched(M68K &c) {
        if (!shmup::Protected(static_cast<Board &>(c.bus))) {
            return false;
        }
        c.pc = Safe;
        return true;
    }

    // (the hooks above do it, each time the game asks)
    void Invincible(Board &, bool) {}
    void InfiniteShips(Board &b) {
        if (InStage(b) && static_cast<int8_t>(Byte(b, kShips)) < 2) {
            SetByte(b, kShips, 2);
        }
    }
    void InfiniteBursts(Board &b) {
        if (InStage(b) && Word(b, kGauge) < kFullGauge) {
            SetWord(b, kGauge, kFullGauge);
        }
    }
    void MaxPower(Board &b) {
        if (InStage(b) && Byte(b, kPower) < kFullPower) {
            SetByte(b, kPower, kFullPower);
        }
    }

    void Add(std::vector<HitBox> &out, float x0, float y0, float x1, float y1, HitBox::Kind kind) {
        if (x1 > 0 && x0 < 320 && y1 > 0 && y0 < 224) {
            out.push_back({x0, y0, x1, y1, kind, 2});
        }
    }
    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InStage(b)) {
            return;
        }
        const int enemies = Byte(b, kEnemyBoxCount);
        for (int i = 0; i < enemies && i < 32; i++) {
            const uint32_t e = kEnemyBoxes + static_cast<uint32_t>(i) * 10u;
            Add(out, SWord(b, e), SWord(b, e + 4), static_cast<float>(SWord(b, e + 2) + 1), static_cast<float>(SWord(b, e + 6) + 1),
                HitBox::Body);
        }
        // Half of a shot's height, by its kind (09435F)
        for (uint32_t v = 0; v < 8; v++) {
            const uint32_t e = kVolleys + v * 0x36u;
            if (Byte(b, e + 0x1B) == 0) {
                continue;
            }
            const int half = b.program[0x09435Fu + Byte(b, e + 0x1E)], x = SWord(b, e);
            for (uint32_t s = 0; s < Byte(b, e + 0x1C) && s < 6; s++) {
                if (Byte(b, e + 0x1D) & (1u << s)) {
                    const int y = SWord(b, e + 2 + s * 2) >> 4;
                    Add(out, static_cast<float>(x - 8), static_cast<float>(y - half), static_cast<float>(x + 9),
                        static_cast<float>(y + half + 1), HitBox::Shot);
                }
            }
        }
        // How near a bullet of each kind must come, across and down (0945AA; 0: it does not hit)
        const int bullets = Byte(b, kBulletCount);
        for (int i = 0; i < bullets; i++) {
            const uint32_t e = kBullets + static_cast<uint32_t>(i) * 0x12u;
            const uint8_t kind = Byte(b, e + 0xE);
            const int r = kind < 16 ? b.program[0x0945AAu + kind] : 0;
            if (Byte(b, e + 0xC) == 0 || r == 0) {
                continue;
            }
            const int x = SWord(b, e) >> 4, y = SWord(b, e + 2) >> 4;
            Add(out, static_cast<float>(x - r + 1), static_cast<float>(y - r + 1), static_cast<float>(x + r), static_cast<float>(y + r),
                HitBox::Bullet);
        }
        if (Byte(b, kShipThere)) {
            const int x = SWord(b, kShipX) >> 4, y = SWord(b, kShipY) >> 4;
            Add(out, static_cast<float>(x), static_cast<float>(y), static_cast<float>(x + 1), static_cast<float>(y + 1), HitBox::Ship);
        }
    }

    // From power-on to a Story game's stage: Start at the title and on the menu, its cursor kept on Story, and through the
    // scenes before the stage
    int UnseenTo(Board &b, int /*stage*/, bool toBoss) {
        if (b.frame >= 4000) {
            return -1;
        }
        if (InStage(b) && Byte(b, kShipThere) && (!toBoss || BossOn(b))) {
            return -1;
        }
        if (b.frame < 420) {
            return 0;
        }
        if (Byte(b, kBiosMode) != 2) {
            SetByte(b, kMenuCursor, 0);
        }
        // (in the stage itself Start is Pause; before a boss gone to at once it ends the radio talk the boss waits for)
        if (InStage(b) && Byte(b, kShipThere) && Byte(b, kGoingToBoss) == 0) {
            return 0;
        }
        return b.frame % 30 < 4 ? kUnseenStart : 0;
    }

    shmup::Facts Facts() {
        shmup::Facts f;
        f.stages = {"1 Lunar Shipyard",   "2 The Ocean Front", "3 Shin Tokyo", "4 The Asteroid Field", "5 Inside the Hive",
                    "6 Ten Years Later", "7 Zero Hour"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kFirstStagePc, "a new game's first stage", FirstStage);
                AddHook(kStagePartPc, "the part of the stage to begin at", StagePart);
                AddHook(kShipHitPc, "the ship is hit", ShipHit);
                AddHook(kWallPc, "the ship touches a wall", WallTouched<kWallSafePc>);
                AddHook(kFloorPc, "the ship touches the ground", WallTouched<kFloorSafePc>);
            }
        };
        f.stage = CurrentStage;
        f.inStage = InStage;
        f.bossOn = BossOn;
        f.unseenTo = UnseenTo;
        f.invincible = Invincible;
        f.infiniteShips = InfiniteShips;
        f.infiniteBombs = InfiniteBursts;
        f.bombsLabel = "Infinite Z-Bursts";
        f.bombsHelp = "The Z gauge stays full.";
        f.maxPower = MaxPower;
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Bullet) | (1u << HitBox::Body) | (1u << HitBox::Shot);
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = shmup::MakeGame(Facts());
        // (its own sound program: 10 to 18 the music, 0F stops it, 40 on the effects)
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0x10, 0x19, 0x0F, 0};
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
