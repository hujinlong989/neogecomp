// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Shock Troopers: 2nd Squad (1998, Saurus): facts for the run-and-gun toolkit (runtime/runngun.h).
//
// Work RAM notes (base a5 = 0x108000; the first game's engine, moved about; found in the game's 68000 code):
//   0x10800A (u16)      : major game mode (0x24 = active stage play)
//   0x108F7A (u32)      : stage timer (BCD: 0x00990000 = 99; 01B5B0 counts it down)
//   0x108F84 (u16)      : stage ID (stride 4, into the table of stages' scripts at 0xC0000; read at 01B526)
//   0x108FF6 / 0x1090F6 : P1 / P2 stats (stride 0x100; an object's +0xD4 points here):
//       +0x16 (u32) : score (BCD); +0x28 (u16) : bombs; +0x9E, +0xA0 (u16) : health as the life bar shows it
//   0x100100 / 0x102100 : P1 / P2 live objects (stride 0x2000; +0x100 = torso child holding active box indices):
//       +0x27 (s8)  : invincibility flag (<0 = immune to damage)
//       +0x74 (u8)  : X; +0x76 (u8), +0x4C (s8), +0x7A (s8) : ground Y, offset, altitude (the test at 003D64)
//       +0x94 / +0x96 / +0x98 (s16) : attack, hurt and push box index into the ROM table at Long(ROM, 0x030028)
//       +0xB4 (s16) : live HP (0x1001B4 / 0x1021B4)
//   Collision object lists (0xFFFF-terminated u16 Work RAM offsets):
//       0x108922 & 0x108954 : player shots, 0x108A08 : enemies, 0x108A8A : enemy bullets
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
    constexpr uint32_t kStageTimer = 0x108F7A;
    constexpr uint32_t kStage = 0x108F84;
    constexpr uint32_t kFullHealth = 0x108FDE; // (by the board's difficulty)

    constexpr uint32_t kP1Stats = 0x108FF6, kP2Stats = 0x1090F6;
    constexpr uint32_t kP1Obj = 0x100100, kP2Obj = 0x102100;

    // (each a list of objects' addresses, ending in a negative word: what the tests at 00395A and 0039DE go through)
    constexpr uint32_t kListP1Shots = 0x108922;
    constexpr uint32_t kListP2Shots = 0x108954;
    constexpr uint32_t kListEnemies = 0x108A08;
    constexpr uint32_t kListEBullets = 0x108A8A;

    constexpr uint32_t kBiosP1Active = 0x10FDB6, kBiosP2Active = 0x10FDB7;

    // A stage's load: its script by kStage from the table at 0C0000
    constexpr uint32_t kLoadStagePc = 0x01B526;
    // An enemy's or bullet's attack box against a player's hurt box: the next player, instead
    constexpr uint32_t kPlayerTestPc = 0x003B68, kPlayerTestNext = 0x003B58;

    // Stages in order -> their IDs (stride 4; what follows each is the table at 01CF16, two ways after the first)
    constexpr uint16_t kStageIds[] = {0x00, 0x04, 0x08, 0x0C, 0x10, 0x14, 0x1C, 0x20};
    constexpr int kStages = static_cast<int>(std::size(kStageIds));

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
        const uint16_t id = Word(b, kStage);
        for (int i = 0; i < kStages; i++) {
            if (kStageIds[i] == id) {
                return i;
            }
        }
        return -1;
    }

    bool LoadStageHook(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = runngun::TargetStage(b);
        if (want >= 0 && want < kStages && InGame(b) && Word(b, kStage) == 0) {
            SetWord(b, kStage, kStageIds[want]);
        }
        return false;
    }

    // Kept out of harm: no enemy's or bullet's attack box meets a player
    bool PlayerTestHook(M68K &c) {
        if (!runngun::Protected(static_cast<Board &>(c.bus))) {
            return false;
        }
        c.pc = kPlayerTestNext;
        return true;
    }

    void RefillHealth(Board &b, uint32_t biosAddr, uint32_t obj) {
        if (Byte(b, biosAddr) == 0 || Long(b, obj) == 0) {
            return;
        }
        const int16_t full = SWord(b, kFullHealth);
        const int16_t health = SWord(b, obj + 0xB4);
        if (full > 0 && health > 0 && health < full) {
            const uint32_t stats = obj == kP1Obj ? kP1Stats : kP2Stats;
            SetWord(b, obj + 0xB4, static_cast<uint16_t>(full));
            SetWord(b, stats + 0x9E, 0xFFFF); // (the life bar, drawn anew: 01E604)
            SetWord(b, stats + 0xA0, 0);
        }
    }

    void InfiniteHealth(Board &b) {
        if (!InStage(b)) {
            return;
        }
        RefillHealth(b, kBiosP1Active, kP1Obj);
        RefillHealth(b, kBiosP2Active, kP2Obj);
    }

    void InfiniteBombs(Board &b) {
        if (!InStage(b)) {
            return;
        }
        for (const uint32_t stats : {kP1Stats, kP2Stats}) {
            if (Byte(b, stats == kP1Stats ? kBiosP1Active : kBiosP2Active) != 0 && Word(b, stats + 0x28) < 10) {
                SetWord(b, stats + 0x28, 10);
            }
        }
    }

    void InfiniteTime(Board &b) {
        if (InStage(b) && Word(b, kStageTimer) != 0 && Word(b, kStageTimer) < 0x99) {
            SetWord(b, kStageTimer, 0x99);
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
        const int wx = Byte(b, obj + 0x74);
        const int wy = Byte(b, obj + 0x76);
        const int wz = static_cast<int8_t>(Byte(b, obj + 0x4C)) + static_cast<int8_t>(Byte(b, obj + 0x7A));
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
        for (const uint32_t player : {kP1Obj, kP2Obj}) {
            const uint32_t torso = player + 0x100;
            if (Byte(b, player == kP1Obj ? kBiosP1Active : kBiosP2Active) == 0 || Long(b, player) == 0 || Long(b, torso) == 0) {
                continue;
            }
            PushObjBox(b, tbl, torso, 0x94, HitBox::Shot, out);
            if (static_cast<int8_t>(Byte(b, player + 0x27)) >= 0) {
                PushObjBox(b, tbl, torso, 0x96, HitBox::Ship, out);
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

    runngun::Facts Facts() {
        runngun::Facts f;
        f.stages = {"Stage 1", "Stage 2 (quarry)", "Stage 2 (riverside)", "Stage 3 (convoy)", "Stage 3 (street)", "Stage 4", "Stage 5", "Last stage"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kLoadStagePc, "load stage", LoadStageHook);
                AddHook(kPlayerTestPc, "player hit test", PlayerTestHook);
            }
        };
        f.stage = CurrentStage;
        f.inStage = InStage;
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.invincible = [](Board &, bool) {}; // (PlayerTestHook)
        f.infiniteHealth = InfiniteHealth;
        f.infiniteBombs = InfiniteBombs;
        f.infiniteTime = InfiniteTime;
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Bullet) | (1u << HitBox::Body) | (1u << HitBox::Shot);
        f.score = [](const Board &b) { return InGame(b) ? FromBcd(Long(b, kP1Stats + 0x16)) : 0u; };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = runngun::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x5385, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C | 1u << 0x1E;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
