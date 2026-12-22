// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Andro Dunos (1992, Visco): facts for the shoot-'em-up toolkit (runtime/shmup.h).
//
// Work RAM notes (found from RAM logs and write watches of scripted games, checked in the game's 68000 code):
//   0x10FDAF (u8)       : the BIOS's user mode: 2 while a game is played (1 in the title and the demonstration)
//   0x10FDB6, B7 (u8)   : player 1's and 2's BIOS flag: 1 in the game, 3 after the last ship (the continue)
//   0x100340, 0x100380  : player 1's and player 2's records (0x40 apart, cleared at 0x00D216):
//       +0x02 (u16) : ships, the one flown included (3 at the start; one is taken at 0x005E1C, and 0 ends the game)
//       +0x10..0x13 (u8) : the weapons' levels: 0 the main shot (most 7), 1 to 3 the others (most 5; 0x005B50 takes a
//                          capsule's: the capsule's +0x48 says which); the HUD's four boxes
//       +0x30 (u16) : the rolling shot's charge, five for each level of weapon 3 (0x005BA4)
//   0x100190 (u16)      : the stage's place in the game's order (the stage card's, and 0x100190 is copied to 0x1001AE at
//                          0x000B80); 0x00B566 sets 5 for a new game; the order is 5, 2, 3, 0, 4, 6, 7 (the table at
//                          0x00B6E6 gives the next: its value less one), then 5 again
//   0x1000D4 (u16)      : the stage's number, 1 to 7 (0x00875A, from the table at 0x00B706, as the stage card is shown);
//                          0 before the first stage's card is done
//   0x1002F2 (u16)      : not 0 from the boss's defeat to the next stage's start (2, 5, 9: the stage clear)
//   0x1001B8 (u16)      : 1 from the boss's arrival to the next stage
//   0x10008E, 0x100090 (u16) : the picture's place in the stage: across and down (every object's +6 and +8 less these
//                          are its place on the 320 x 224 screen)
//   0x101000 on         : the objects, 0x56 bytes each: +6 across, +8 down, +0x1A, +0x1C, +0x1E, +0x20 the box's
//                          left, top, right and bottom from there (both ends in it), +0x3E its life, +0x48 a ship's
//                          respawn guard
//   0x105500            : the seven lists the collision test (0x005748) takes: an 8 byte header each, the end (0
//                          for none) and the start of the pointers, 4 bytes each:
//       0 the ships           1 the ships' shots      2 enemies (touching one takes a ship; shots wound them)
//       3 enemy bullets       4 the ground (a wall or a turret: takes shots, and a ship that touches it)
//       5 capsules, items     6 the rolling shot's balls (they take enemies and bullets)
//     the pairs: 0-2 at 0x005D08, 0-3 at 0x005C90, 0-4 at 0x005CF0, 0-5 at 0x005AC0, 1-2 at 0x005954,
//     1-4 at 0x005CC8, 6-2 and 6-3 at 0x005A1C. A ship hit goes in them to 0x005D3E, where 0x005D6A takes it; the
//     game's own guard (+0x48 not 0) leaves each of the first three, and the walls of the ground are tested at 0x00D45E.
// There is no bomb in this game: the shoot-'em-ups' Infinite bombs and Full charge are left out.
#include "../../../runtime/native68k.h"
#include "../../../runtime/shmup.h"

namespace neogecomp {

namespace {
    using shmup::Byte;
    using shmup::Long;
    using shmup::SetByte;
    using shmup::SetWord;
    using shmup::SWord;
    using shmup::Word;

    constexpr uint32_t kUserMode = 0x10FDAF;
    constexpr uint32_t kBiosActive[2] = {0x10FDB6, 0x10FDB7};
    constexpr uint32_t kPlayer[2] = {0x100340, 0x100380};
    constexpr uint32_t kStageNumber = 0x1000D4, kStageId = 0x100190, kClear = 0x1002F2, kBoss = 0x1001B8;
    constexpr uint32_t kScrollX = 0x10008E, kScrollY = 0x100090;
    constexpr uint32_t kLists = 0x105500;
    constexpr int kStages = 7;
    // (the BIOS's check of the RAM is over by then, and nothing here is the game's before)
    constexpr uint64_t kBooted = 350;
    // The place in the game's order of each stage's card
    constexpr uint16_t kStageIds[kStages] = {5, 2, 3, 0, 4, 6, 7};

    constexpr uint32_t kNewGamePc = 0x00B56E;     // a new game: the first stage's place is set, the game goes on from here
    constexpr uint32_t kEnemyHitPc = 0x005D08;    // a ship against an enemy
    constexpr uint32_t kBulletHitPc = 0x005C90;   // a ship against a bullet
    constexpr uint32_t kGroundHitPc = 0x005CF0;   // a ship against the ground
    constexpr uint32_t kWallTestPc = 0x00D45E;    // a ship against the walls
    constexpr uint32_t kEnemyGuardedPc = 0x005D56, kHitGuardedPc = 0x005CC2, kWallGuardedPc = 0x00D494;

    bool Playing(const Board &b) {
        return b.frame >= kBooted && Byte(b, kUserMode) == 2;
    }
    bool InGame(const Board &b, int side) {
        return Playing(b) && Byte(b, kBiosActive[side]) == 1;
    }
    bool InStage(const Board &b) {
        return (InGame(b, 0) || InGame(b, 1)) && Word(b, kStageNumber) != 0 && Word(b, kClear) == 0;
    }
    int Stage(const Board &b) {
        const int n = Word(b, kStageNumber);
        return InStage(b) && n >= 1 && n <= kStages ? n - 1 : -1;
    }
    bool BossOn(const Board &b) {
        return InStage(b) && Word(b, kBoss) != 0;
    }

    // The stage chosen: the first stage's place in the order is the chosen one's
    bool NewGame(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = shmup::TargetStage(b);
        if (stage > 0 && stage < kStages) {
            SetWord(b, kStageId, kStageIds[stage]);
        }
        return false;
    }
    // A ship the game's own guard (a ship just back) would leave: as the game does there, without the guard's blinking
    bool Guarded(M68K &c) {
        if (!shmup::Protected(static_cast<Board &>(c.bus))) {
            return false;
        }
        c.pc = c.pc == kEnemyHitPc ? kEnemyGuardedPc : c.pc == kWallTestPc ? kWallGuardedPc : kHitGuardedPc;
        return true;
    }

    void Invincible(Board &, bool) {
        // (the hooks do it)
    }
    void InfiniteShips(Board &b) {
        for (int side = 0; side < 2; side++) {
            const uint32_t ships = kPlayer[side] + 2;
            if (InGame(b, side) && Word(b, ships) < 3) {
                SetWord(b, ships, 3);
            }
        }
    }
    void MaxPower(Board &b) {
        static const uint8_t full[4] = {7, 5, 5, 5};
        for (int side = 0; side < 2; side++) {
            if (!InGame(b, side)) {
                continue;
            }
            for (uint32_t i = 0; i < 4; i++) {
                SetByte(b, kPlayer[side] + 0x10 + i, full[i]);
            }
            SetWord(b, kPlayer[side] + 0x30, 25);
        }
    }

    template <class F>
    void EachObject(const Board &b, int list, F visit) {
        const uint32_t header = kLists + 8u * static_cast<uint32_t>(list);
        const uint32_t end = Long(b, header), start = Long(b, header + 4);
        if (end == 0 || start < 0x100000 || end < start || end - start > 0x400) {
            return;
        }
        for (uint32_t p = start; p < end; p += 4) {
            const uint32_t object = Long(b, p);
            if (object >= 0x101000 && object < 0x105500) {
                visit(object);
            }
        }
    }

    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!Playing(b)) {
            return;
        }
        static const HitBox::Kind kinds[7] = {HitBox::Ship,   HitBox::Shot,   HitBox::Body,  HitBox::Bullet,
                                              HitBox::Ground, HitBox::Pickup, HitBox::Shot};
        const int sx = Word(b, kScrollX), sy = Word(b, kScrollY);
        for (int list = 0; list < 7; list++) {
            EachObject(b, list, [&](uint32_t o) {
                const int x = Word(b, o + 6) - sx, y = Word(b, o + 8) - sy;
                const float x0 = static_cast<float>(static_cast<int16_t>(x + SWord(b, o + 0x1A)));
                const float y0 = static_cast<float>(static_cast<int16_t>(y + SWord(b, o + 0x1C)));
                // (the test counts both ends in the box)
                const float x1 = static_cast<float>(static_cast<int16_t>(x + SWord(b, o + 0x1E))) + 1;
                const float y1 = static_cast<float>(static_cast<int16_t>(y + SWord(b, o + 0x20))) + 1;
                if (x1 <= x0 || y1 <= y0 || x1 < 0 || x0 >= 320 || y1 < 0 || y0 >= 224) {
                    return;
                }
                out.push_back({x0, y0, x1, y1, kinds[list], 2});
            });
        }
    }

    // From power-on: coin and Start, then nothing (the stage card, then the stage) until the stage begins, or its boss comes
    int UnseenTo(Board &b, int /*stage*/, bool toBoss) {
        if (b.frame >= (toBoss ? 30000u : 6000u)) {
            return -1;
        }
        if (InStage(b)) {
            if (!toBoss || BossOn(b)) {
                return -1;
            }
            return 0;
        }
        if (b.frame < 360) {
            return 0;
        }
        if (!Playing(b)) {
            const uint64_t t = (b.frame - 360) % 40;
            if (t < 4) {
                return kUnseenCoin;
            }
            if (t >= 16 && t < 20) {
                return kUnseenStart;
            }
            return 0;
        }
        // (the first stage opens with the game's HOW TO PLAY, which a button ends)
        return (b.frame - 360) % 30 < 4 ? static_cast<int>(kInButton1) : 0;
    }

    shmup::Facts Facts() {
        shmup::Facts f;
        f.stages = {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6", "Stage 7"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kNewGamePc, "new game", NewGame);
                AddHook(kEnemyHitPc, "ship against an enemy", Guarded);
                AddHook(kBulletHitPc, "ship against a bullet", Guarded);
                AddHook(kGroundHitPc, "ship against the ground", Guarded);
                AddHook(kWallTestPc, "ship against the walls", Guarded);
            }
        };
        f.stage = Stage;
        f.inStage = InStage;
        f.bossOn = BossOn;
        f.unseenTo = UnseenTo;
        f.invincible = Invincible;
        f.infiniteShips = InfiniteShips;
        f.maxPower = MaxPower;
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Bullet) | (1u << HitBox::Body) | (1u << HitBox::Shot) |
                     (1u << HitBox::Ground) | (1u << HitBox::Pickup);
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = shmup::MakeGame(Facts());
        // (SNK's driver, Ver 1: the commands' types from 0x46C0 in M1, a song's type 2; songs 21 to 34. Command 60 has
        // type 2 too, but is a sound the game sends again every few frames, not music: so musicBelow; the game never
        // fades, and 20 stops the music)
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x46C0, 0x00, 0, 0x35, 0x20, 0};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        return g;
    }();
    return game;
}

} // namespace neogecomp
