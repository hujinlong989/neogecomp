// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Shock Troopers (1997, Saurus): facts for the run-and-gun toolkit (runtime/runngun.h).
//
// Work RAM notes (base a5 = 0x108000; found from RAM diffs and the game's 68000 code):
//   0x10800A (u16)      : major game mode (0x24 = active stage play)
//   0x108D00 (u32)      : stage timer (BCD in high word: 0x00990000 = 99)
//   0x108D1A (u16)      : next stage ID (stride 4: Jungle 0x00..0x10, Mountain 0x14..0x24, Valley 0x28..0x38, Final 0x48)
//   0x108D1C (u16)      : current stage ID (0xFFFC before first stage starts)
//   0x108DA0 / 0x108FA0 : P1 / P2 stats (stride 0x200):
//       +0x08 (u16) : max HP (0x40 Lonely Wolf, 0x30 Team Battle)
//       +0x12 (u32) : score (BCD)
//       +0x17 (u8)  : active trooper slot offset (0, 4, 8)
//       +0x20 (3x4B): roster slots (u16 charId, 0xFFFC = dead; u8 ?; u8 bombs)
//       +0x9A (u16) : current HP shadow (0x108E3A / 0x10903A)
//   0x100100 / 0x102100 : P1 / P2 live objects (stride 0x2000; +0x100 = torso child holding active box indices):
//       +0x27 (s8)  : invincibility flag (<0 = immune to damage)
//       +0x72 (u16) : half-res screen-relative X (high byte used in collision; screenX = 2 * byte - 96)
//       +0x74 (u16) : half-res ground Y (upward; screenY = 368 - 2 * (byte(0x74) + (s8)byte(0x76)))
//       +0x76 (s16) : altitude Z (high byte added to Y in both sprite draw and collision)
//       +0x94 (s16) : attack box index into ROM table at Long(ROM, 0x030028) = 0x067324 (<0 = none)
//       +0x96 (s16) : hurt box index into ROM table at 0x067324 (takes damage from +0x94; <0 = none)
//       +0x98 (s16) : push/body box index into ROM table at 0x067324 (push & pickups; <0 = none)
//       +0xB4 (u16) : live HP (0x1001B4 / 0x1021B4)
//   Collision object lists (0xFFFF-terminated u16 Work RAM offsets):
//       0x108908 : players, 0x108930 & 0x108968 : player shots, 0x108992 : enemies, 0x108A14 : enemy bullets
//   0x10FDB6 / 0x10FDB7 : MVS BIOS P1 / P2 active flags
#include "../../../runtime/native68k.h"
#include "../../../runtime/runngun.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using runngun::Byte;
    using runngun::FromBcd;
    using runngun::Long;
    using runngun::SetByte;
    using runngun::SetWord;
    using runngun::SWord;
    using runngun::Word;

    constexpr uint32_t kGameMode = 0x10800A;
    constexpr uint32_t kStageTimer = 0x108D00;
    constexpr uint32_t kNextStage = 0x108D1A;
    constexpr uint32_t kCurStage = 0x108D1C;

    constexpr uint32_t kP1Stats = 0x108DA0, kP2Stats = 0x108FA0;
    constexpr uint32_t kP1Obj = 0x100100, kP2Obj = 0x102100;

    constexpr uint32_t kListP1Shots = 0x108930;
    constexpr uint32_t kListP2Shots = 0x108968;
    constexpr uint32_t kListEnemies = 0x108992;
    constexpr uint32_t kListEBullets = 0x108A14;

    constexpr uint32_t kBiosP1Active = 0x10FDB6, kBiosP2Active = 0x10FDB7;
    constexpr uint32_t kBiosPads = 0x10FD94; // (the BIOS's reading of the pads, 6 bytes a player: +1 the frame before's, +2 now's)

    // 0x018ED2: stage-load routine entry (reads 0xD1A(a5) at 0x018EE6 to load stage script from $A0000)
    constexpr uint32_t kLoadStagePc = 0x018ED2;

    // 16 selectable stages (in route order) -> internal stage IDs (stride 4)
    constexpr uint16_t kStageIds[16] = {
        0x00, 0x04, 0x08, 0x0C, 0x10, // Jungle 1..5
        0x14, 0x18, 0x1C, 0x20, 0x24, // Mountain 1..5
        0x28, 0x2C, 0x30, 0x34, 0x38, // Valley 1..5
        0x48                          // Final Stage (Bloody Scorpion HQ)
    };

    bool InGame(const Board &b) {
        return b.frame >= 800 && (Byte(b, kBiosP1Active) != 0 || Byte(b, kBiosP2Active) != 0);
    }

    bool InStage(const Board &b) {
        if (!InGame(b) || Word(b, kGameMode) != 0x0024u) {
            return false;
        }
        return Long(b, kP1Obj) != 0 || Long(b, kP2Obj) != 0;
    }

    int CurrentStage(const Board &b) {
        if (!InStage(b)) {
            return -1;
        }
        const uint16_t id = Word(b, kNextStage);
        for (int i = 0; i < 16; i++) {
            if (kStageIds[i] == id) {
                return i;
            }
        }
        return -1;
    }

    bool LoadStageHook(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = runngun::TargetStage(b);
        if (want >= 0 && want < 16 && Word(b, kCurStage) == 0xFFFCu) {
            SetWord(b, kNextStage, kStageIds[want]);
        }
        return false;
    }

    void RefillHealth(Board &b, uint32_t biosAddr, uint32_t stats, uint32_t obj) {
        if (Byte(b, biosAddr) == 0 || Long(b, obj) == 0) {
            return;
        }
        const uint16_t maxHp = Word(b, stats + 0x08);
        if (maxHp == 0 || maxHp > 0x80) {
            return;
        }
        if (Word(b, obj + 0xB4) < maxHp) {
            SetWord(b, obj + 0xB4, maxHp);
        }
        if (Word(b, stats + 0x9A) < maxHp) {
            SetWord(b, stats + 0x9A, maxHp);
        }
    }

    void Invincible(Board &b, bool on) {
        if (!on || !InStage(b)) {
            return;
        }
        if (Byte(b, kBiosP1Active) && Long(b, kP1Obj) != 0) {
            SetWord(b, kP1Obj + 0x100 + 0x98, 0xFFFFu);
            RefillHealth(b, kBiosP1Active, kP1Stats, kP1Obj);
        }
        if (Byte(b, kBiosP2Active) && Long(b, kP2Obj) != 0) {
            SetWord(b, kP2Obj + 0x100 + 0x98, 0xFFFFu);
            RefillHealth(b, kBiosP2Active, kP2Stats, kP2Obj);
        }
    }

    void InfiniteHealth(Board &b) {
        if (!InStage(b)) {
            return;
        }
        RefillHealth(b, kBiosP1Active, kP1Stats, kP1Obj);
        RefillHealth(b, kBiosP2Active, kP2Stats, kP2Obj);
    }

    void RefillLives(Board &b, uint32_t biosAddr, uint32_t stats) {
        if (Byte(b, biosAddr) == 0) {
            return;
        }
        const uint8_t slotOff = Byte(b, stats + 0x17);
        if (slotOff > 8 || (slotOff & 3) != 0) {
            return;
        }
        const uint16_t activeChar = Word(b, stats + 0x20 + slotOff);
        if (activeChar == 0xFFFCu) {
            return;
        }
        for (uint32_t s = 0; s < 12; s += 4) {
            if (Word(b, stats + 0x20 + s) == 0xFFFCu) {
                SetWord(b, stats + 0x20 + s, activeChar);
            }
        }
    }

    void InfiniteLives(Board &b) {
        if (!InStage(b)) {
            return;
        }
        RefillLives(b, kBiosP1Active, kP1Stats);
        RefillLives(b, kBiosP2Active, kP2Stats);
    }

    void RefillBombs(Board &b, uint32_t biosAddr, uint32_t stats) {
        if (Byte(b, biosAddr) == 0) {
            return;
        }
        const uint8_t slotOff = Byte(b, stats + 0x17);
        if (slotOff <= 8 && (slotOff & 3) == 0 && Byte(b, stats + 0x23 + slotOff) < 10) {
            SetByte(b, stats + 0x23 + slotOff, 10);
        }
    }

    void InfiniteBombs(Board &b) {
        if (!InStage(b)) {
            return;
        }
        RefillBombs(b, kBiosP1Active, kP1Stats);
        RefillBombs(b, kBiosP2Active, kP2Stats);
    }

    void InfiniteTime(Board &b) {
        if (!InStage(b)) {
            return;
        }
        if (Byte(b, kStageTimer + 1) < 0x99) {
            SetByte(b, kStageTimer + 1, 0x99);
            SetByte(b, kStageTimer + 5, 0x99);
        }
    }

    uint32_t RomLong(const Board &b, uint32_t addr) {
        if (addr + 4 > b.program.size()) {
            return 0;
        }
        return static_cast<uint32_t>(b.program[addr]) << 24 | static_cast<uint32_t>(b.program[addr + 1]) << 16 |
               static_cast<uint32_t>(b.program[addr + 2]) << 8 | b.program[addr + 3];
    }

    void PushObjBox(const Board &b, uint32_t tbl, uint32_t obj, uint32_t boxOff, HitBox::Kind kind, std::vector<HitBox> &out) {
        const int16_t idx = SWord(b, obj + boxOff);
        if (idx < 0) {
            return;
        }
        const uint32_t entry = tbl + static_cast<uint32_t>(idx);
        if (entry + 4 > b.program.size()) {
            return;
        }
        const int8_t dx = static_cast<int8_t>(b.program[entry]);
        const int8_t dy = static_cast<int8_t>(b.program[entry + 1]);
        const uint8_t w = b.program[entry + 2];
        const uint8_t h = b.program[entry + 3];
        if (w == 0 || h == 0) {
            return;
        }
        const int wx = Byte(b, obj + 0x72);
        const int wy = Byte(b, obj + 0x74);
        const int wz = static_cast<int8_t>(Byte(b, obj + 0x76));
        const float x0 = static_cast<float>(2 * (wx + dx) - 96);
        const float x1 = x0 + static_cast<float>(2 * w);
        const float y0 = static_cast<float>(368 - 2 * (wy + wz + dy + h));
        const float y1 = static_cast<float>(368 - 2 * (wy + wz + dy));
        if (x1 <= x0 || y1 <= y0 || x1 < 0 || x0 >= 320 || y1 < 0 || y0 >= 224) {
            return;
        }
        out.push_back({x0, y0, x1, y1, kind, 2});
    }

    void ReadList(const Board &b, uint32_t tbl, uint32_t listAddr, uint32_t boxOff, HitBox::Kind kind,
                  std::vector<HitBox> &out) {
        for (int i = 0; i < 64; i++) {
            const int16_t w = SWord(b, listAddr + static_cast<uint32_t>(i) * 2u);
            if (w < 0) {
                break;
            }
            if (w == 0) {
                continue;
            }
            const uint32_t obj = 0x100000u | static_cast<uint16_t>(w);
            if (Long(b, obj) == 0) {
                continue;
            }
            PushObjBox(b, tbl, obj, boxOff, kind, out);
        }
    }

    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InStage(b)) {
            return;
        }
        const uint32_t tbl = RomLong(b, 0x030028u);
        if (tbl == 0 || tbl >= b.program.size()) {
            return;
        }
        ReadList(b, tbl, kListEnemies, 0x96, HitBox::Body, out);
        ReadList(b, tbl, kListEnemies, 0x94, HitBox::Bullet, out);
        ReadList(b, tbl, kListP1Shots, 0x94, HitBox::Shot, out);
        ReadList(b, tbl, kListP2Shots, 0x94, HitBox::Shot, out);
        ReadList(b, tbl, kListEBullets, 0x94, HitBox::Bullet, out);
        if (Byte(b, kBiosP1Active) && Long(b, kP1Obj) != 0 && Long(b, kP1Obj + 0x100) != 0) {
            PushObjBox(b, tbl, kP1Obj + 0x100, 0x94, HitBox::Shot, out);
            if (static_cast<int8_t>(Byte(b, kP1Obj + 0x27)) >= 0) {
                PushObjBox(b, tbl, kP1Obj + 0x100, 0x96, HitBox::Ship, out);
            }
        }
        if (Byte(b, kBiosP2Active) && Long(b, kP2Obj) != 0 && Long(b, kP2Obj + 0x100) != 0) {
            PushObjBox(b, tbl, kP2Obj + 0x100, 0x94, HitBox::Shot, out);
            if (static_cast<int8_t>(Byte(b, kP2Obj + 0x27)) >= 0) {
                PushObjBox(b, tbl, kP2Obj + 0x100, 0x96, HitBox::Ship, out);
            }
        }
    }

    int UnseenTo(Board &b, int stage, bool /*toBoss*/) {
        if (b.frame >= 3500) {
            return -1;
        }
        if (stage < 0) {
            // Score attack: insert 1 credit, press Start, hand control to player 1 at mode/character select
            if (b.frame >= 960 && Byte(b, kBiosP1Active) != 0) {
                return -1;
            }
            if (b.frame >= 820 && b.frame < 824) {
                return kUnseenCoin;
            }
            if (b.frame >= 900 && b.frame < 904) {
                return kUnseenStart;
            }
            return 0;
        }
        // Begin at the stage: start game, tap A through How to play, Mode select, Character select, Route select
        if (InStage(b)) {
            return -1;
        }
        if (b.frame < 820) {
            return 0;
        }
        if (Byte(b, kBiosP1Active) == 0) {
            const uint64_t t = (b.frame - 820) % 40;
            if (t < 4) {
                return kUnseenCoin;
            }
            if (t >= 16 && t < 20) {
                return kUnseenStart;
            }
            return 0;
        }
        if (((b.frame - 820) % 30) < 4) {
            return static_cast<int>(kInButton1);
        }
        return 0;
    }

    // ---- Twin stick: the second stick's aim (runngun::Aim) ----
    // The game has the way a soldier goes (+0xA6 of its object) and the way it shoots (+0x1A6, turning to +0x1A8; its
    // shots' at +0x56 of the player's) apart already: Shot tapped while walking keeps the aim and lets the feet go
    // where they will. An aim is Shot tapped (runngun::AimShoots), its way set by the second stick instead of the first.
    constexpr uint32_t kReadPad = 0x00E184;      // a player's pad copied from the BIOS's bytes (a1) to the game's (a0)
    constexpr uint32_t kShootStanding = 0x00BC8A; // a soldier on foot shooting, standing (a3 its player, a4 its object)
    constexpr uint32_t kShootWalking = 0x00BCB0;  // ... and walking
    constexpr uint32_t kHoldStanding = 0x00BCF2, kHoldWalking = 0x00BD00; // ... and between two shots, the aim held (+0x1A6 as it was)
    constexpr uint32_t kStanding = 0x00BC26, kWalking = 0x00BC44;         // ... and not shooting (the aim the feet's way)
    constexpr uint32_t kShootStandingOn = 0x00BCA8, kShootWalkingOn = 0x00BCC8; // (past where each takes the feet's way)
    constexpr uint32_t kSlantStage = 0x108D2E; // (negative: the stage's diagonals are the second set)

    // The game's own angles for the eight ways, clockwise from up (its table at 00BACA)
    uint16_t AimAngle(const Board &b, uint32_t aim) {
        static constexpr uint16_t kWays[2][8] = {{0x00, 0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70},
                                                 {0x00, 0x16, 0x20, 0x2A, 0x40, 0x56, 0x60, 0x6A}};
        return kWays[SWord(b, kSlantStage) < 0 ? 1 : 0][(aim - 1) & 7];
    }

    int SideOf(const M68K &c) {
        return (c.a[4] & 0xFFFFFFu) == kP1Obj ? 0 : (c.a[4] & 0xFFFFFFu) == kP2Obj ? 1 : -1;
    }

    bool ReadPadHook(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const uint32_t pad = c.a[1] & 0xFFFFFFu;
        const int side = pad == kBiosPads ? 0 : pad == kBiosPads + 6 ? 1 : -1;
        if (side >= 0 && InStage(b)) {
            // (both the BIOS's bytes, of the frame before and of now; the game's player at a0: +4 what it last took as
            // held, +0x4E what it is doing, 8 to F shooting, and +0x58 whether another thing may begin)
            const uint32_t player = c.a[0];
            const bool shooting = (Word(b, player + 0x4E) & 0xF8u) == 8 && Byte(b, player + 0x58) == 0;
            const uint8_t grenade = kInButton3;
            runngun::AimShoots(b, side, b.ram[(pad + 1) & 0xFFFF], b.ram[(pad + 2) & 0xFFFF], Byte(b, player + 4), grenade, shooting);
        }
        return false;
    }

    // The way shot set as the game's code here sets it from the feet's, then on in that code past it
    bool ShootHook(M68K &c, uint32_t pose, uint32_t on, bool standing) {
        Board &b = static_cast<Board &>(c.bus);
        const int side = SideOf(c);
        const uint32_t aim = side < 0 ? 0 : runngun::Aim(b, side);
        if (!aim) {
            return false;
        }
        const uint16_t angle = AimAngle(b, aim);
        const uint32_t object = c.a[4], player = c.a[3];
        if (standing) {
            SetWord(b, object + 0xA6, angle); // (the feet too: nothing else turns them)
            SetWord(b, object + 0x1A6, angle);
        }
        SetWord(b, object + 0x1A8, angle);
        SetWord(b, player + 0x56, angle);
        c.d[0] = (c.d[0] & 0xFFFF0000u) | pose;
        c.pc = on;
        return true;
    }
    bool ShootStandingHook(M68K &c) {
        return ShootHook(c, 0x26, kShootStandingOn, true);
    }
    bool ShootWalkingHook(M68K &c) {
        return ShootHook(c, 0x28, kShootWalkingOn, false);
    }

    bool HoldHook(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int side = SideOf(c);
        if (const uint32_t aim = side < 0 ? 0 : runngun::Aim(b, side)) {
            SetWord(b, c.a[4] + 0x1A6, AimAngle(b, aim)); // (which the game's code here reads)
        }
        return false;
    }

    // (a slow weapon's next shot not ready: the aim held meanwhile, not the feet's way again)
    bool RestHook(M68K &c, uint32_t held) {
        const int side = SideOf(c);
        if (side < 0 || !runngun::Aim(static_cast<Board &>(c.bus), side)) {
            return false;
        }
        c.pc = held;
        return true;
    }
    bool StandingHook(M68K &c) {
        return RestHook(c, kHoldStanding);
    }
    bool WalkingHook(M68K &c) {
        return RestHook(c, kHoldWalking);
    }

    runngun::Facts Facts() {
        runngun::Facts f;
        f.stages = {"Jungle 1",   "Jungle 2",   "Jungle 3",   "Jungle 4",   "Jungle 5",   "Mountain 1",
                    "Mountain 2", "Mountain 3", "Mountain 4", "Mountain 5", "Valley 1",   "Valley 2",
                    "Valley 3",   "Valley 4",   "Valley 5",   "Final Stage"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kLoadStagePc, "load stage", LoadStageHook);
                AddHook(kReadPad, "read pad", ReadPadHook);
                AddHook(kShootStanding, "shoot standing", ShootStandingHook);
                AddHook(kShootWalking, "shoot walking", ShootWalkingHook);
                AddHook(kHoldStanding, "aim held standing", HoldHook);
                AddHook(kHoldWalking, "aim held walking", HoldHook);
                AddHook(kStanding, "standing", StandingHook);
                AddHook(kWalking, "walking", WalkingHook);
            }
        };
        f.stage = CurrentStage;
        f.inStage = InStage;
        f.twinStick = true;
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.invincible = Invincible;
        f.infiniteHealth = InfiniteHealth;
        f.infiniteLives = InfiniteLives;
        f.infiniteBombs = InfiniteBombs;
        f.infiniteTime = InfiniteTime;
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Bullet) | (1u << HitBox::Body) | (1u << HitBox::Shot);
        f.score = [](const Board &b) { return InGame(b) ? FromBcd(Long(b, kP1Stats + 0x12)) : 0u; };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = runngun::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x5D42, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
