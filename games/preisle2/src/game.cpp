// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Prehistoric Isle 2 (1999, Yumekobo): facts for the shoot-'em-up toolkit (runtime/shmup.h).
//
// Work RAM notes (base a5 = 0x108000; found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x107500             : the first object, the stage's own; the objects are lists by +04 and +08
//     an object: +00 (u32) its routine; +04 (u16) the next to run; +08 (u16) the next one drawn; +0E (u8) its layer, FF = the list's end; +0F (u8) bit 7 =
//     meets the ships, bit 6 = can be shot, bit 5 = a shot meets it too, bits 2 and 3 = player 1's and 2's; +1D (u8) bit 7 =
//     was hit; +24, +28 (s32) its place across and up; +2E (u16) what hit the ship; +38..+3E (four u16) its boxes, as
//     offsets from 0x2E8000 (across, up, width, height), FFFF = none; +50 (u16) a ship's first shot and each shot's next
//     one, and what a thing is to a ship that meets it: from FFF0 down to FF9C an item
//   0x105000, 0x106280   : the two ships, objects with more: +54 (u8) bit 3 = on its way out of the stage; +55 (u8) ships left,
//     this one too; +71 (u8) bombs; +76 (u8) the shot's power, 0 to 10 in fours; +78, +79 (u8) the second weapon's power, 0 to
//     C, and which it is; +7D (u8) frames it cannot be hit
//   0x108434 (u16)       : the stage, 0 to 14 in fours
//   0x10843E, 0x108442 (s32) : the screen's left and bottom edges in the stage
//   0x10C194, 0x10C195 (u8)  : 1 = this player is in the game
//   0x10C1F8             : what the last hit test had, 22 bytes each: the object, then up to four boxes (across, up, width,
//                          height) in the stage's own measure; FFFF ends it (003EA4)
//   0x10D759 (u8)        : bit 2 = the boss is here (00A958); 0x10D75A (u8) bit 7 = the stage is being played
//   The hit test (003D96) is for player 1 in one frame and for player 2 in the next.
#include "../../../runtime/native68k.h"
#include "../../../runtime/shmup.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using shmup::Byte;
    using shmup::Long;
    using shmup::SetByte;
    using shmup::SetWord;
    using shmup::SWord;
    using shmup::Word;

    constexpr uint32_t kShips[2] = {0x105000, 0x106280};
    constexpr uint32_t kFlags = 0x0F, kLives = 0x55, kBombs = 0x71, kPower = 0x76, kSecond = 0x78, kSecondKind = 0x79, kSafe = 0x7D;
    constexpr uint32_t kPicture = 0x18, kAcross = 0x24, kUp = 0x28, kBoxes = 0x38, kNext = 0x50, kRunNext = 0x04;
    constexpr uint32_t kStageRoutine = 0x107500;
    constexpr uint32_t kStage = 0x108434, kLeft = 0x10843E, kBottom = 0x108442;
    constexpr uint32_t kPlaying = 0x10C194, kTested = 0x10C1F8;
    constexpr uint32_t kBoss = 0x10D759, kOn = 0x10D75A;
    constexpr uint32_t kCountdown = 0x10D742;
    constexpr uint32_t kWaiting = 0x10D755; // (a bit for each group of objects not run: the opening holds most of them)
    constexpr uint32_t kBiosMode = 0x10FDAF;
    constexpr uint32_t kBoxLists = 0x1E8000; // (in the program: the hit test has its first bank at 200000)
    constexpr int kStages = 6, kTestedSize = 0x22, kMostTested = 0x50;
    constexpr uint64_t kBooted = 300;

    constexpr uint32_t kIntroDonePc = 0x0087A6;  // the first stage's opening is over: its routine is next
    constexpr uint32_t kIntroGoOnPc = 0x0087AE;
    constexpr uint32_t kStageEnd = 0x0000DE84;   // a stage's end: counts 0x10D742 down, fades out, then the next
    constexpr uint32_t kScenery[2] = {0x00009FBA, 0x0000C064}; // the routines that scroll the two layers
    constexpr uint32_t kRemoved = 0x0001480E;    // the one that takes its object out of the lists
    constexpr uint32_t kNextStagePc = 0x00E1F2;  // the next stage set up (the one after the word at 0x108434)
    constexpr uint32_t kHitPc = 0x010382, kHitNoShipsPc = 0x010F24; // the ship in a4 was hit; the second with no ships to lose (a setting)
    constexpr uint32_t kNotHitPc[2] = {0x010388, 0x010F2A};

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2;
    }
    bool Playing(const Board &b, int side) {
        return InGame(b) && Byte(b, kPlaying + static_cast<uint32_t>(side)) == 1;
    }
    bool InStage(const Board &b) {
        return (Playing(b, 0) || Playing(b, 1)) && (Byte(b, kOn) & 0x80) != 0;
    }
    int Stage(const Board &b) {
        const int stage = Word(b, kStage) / 4;
        return InStage(b) && stage < kStages ? stage : -1;
    }
    // (the last stage is its boss from the start)
    bool BossOn(const Board &b) {
        return InStage(b) && ((Byte(b, kBoss) & 4) != 0 || Stage(b) == kStages - 1);
    }

    void SetRoutine(Board &b, uint32_t object, uint32_t routine) {
        SetWord(b, object, static_cast<uint16_t>(routine >> 16));
        SetWord(b, object + 2, static_cast<uint16_t>(routine));
    }
    // The stage chosen: set up as the game goes from one to the next, once the first one's opening has the ships there (its
    // scenery, which at a stage's real end is over by itself, makes way: one layer's object becomes the stage's end)
    bool IntroDone(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = shmup::TargetStage(b);
        if (stage <= 0 || stage >= kStages || Word(b, kStage) != 0 || !InGame(b)) {
            return false;
        }
        SetByte(b, kWaiting, 0);
        uint32_t object = kStageRoutine;
        for (int n = 0; n < 128 && Word(b, object + kRunNext) < 0x8000; n++) {
            object = 0x100000 | Word(b, object + kRunNext);
            if (Long(b, object) == kScenery[0]) {
                SetRoutine(b, object, kStageEnd);
            } else if (Long(b, object) == kScenery[1]) {
                SetRoutine(b, object, kRemoved);
            }
        }
        SetWord(b, kCountdown, 1);
        c.pc = kIntroGoOnPc;
        return true;
    }
    bool NextStage(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = shmup::TargetStage(b);
        if (stage > 0 && stage < kStages && Word(b, kStage) == 0) { // (the first stage left without having been played)
            SetWord(b, kStage, static_cast<uint16_t>((stage - 1) * 4));
            for (const uint32_t ship : kShips) { // (level, as after any stage: the fifth one's way in turns it from there)
                SetWord(b, ship + kPicture, static_cast<uint16_t>(0x81B8 + (Word(b, ship + 0x10) & 4) * 0x100));
            }
        }
        return false;
    }
    template <int kWhich> bool ShipHit(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        if (!shmup::Protected(b) || !InGame(b)) {
            return false;
        }
        c.pc = kNotHitPc[kWhich];
        return true;
    }

    template <typename F> void EachShip(Board &b, F f) {
        for (int side = 0; side < 2; side++) {
            const uint32_t ship = kShips[side];
            if (Playing(b, side) && InStage(b) && Byte(b, ship + kLives) != 0) {
                f(ship);
            }
        }
    }
    void InfiniteShips(Board &b) {
        EachShip(b, [&](uint32_t ship) {
            if (Byte(b, ship + kLives) < 3) {
                SetByte(b, ship + kLives, 3);
            }
        });
    }
    void InfiniteBombs(Board &b) {
        EachShip(b, [&](uint32_t ship) {
            if (Byte(b, ship + kBombs) < 3) {
                SetByte(b, ship + kBombs, 3);
            }
        });
    }
    void MaxPower(Board &b) {
        EachShip(b, [&](uint32_t ship) {
            SetByte(b, ship + kPower, 0x10);
            SetByte(b, ship + kSecond, 0x0C);
            if (Byte(b, ship + kSecondKind) == 0) {
                SetByte(b, ship + kSecondKind, 4);
            }
        });
    }

    // A box in the stage's measure (up from its bottom), on the screen
    void Add(const Board &b, std::vector<HitBox> &out, int x, int y, int w, int h, HitBox::Kind kind) {
        if (w <= 0 || h <= 0) {
            return;
        }
        x = static_cast<int16_t>(x - SWord(b, kLeft));
        y = static_cast<int16_t>(y - SWord(b, kBottom));
        if (x + w <= 0 || x >= 320 || y + h <= 0 || y >= 224) {
            return;
        }
        out.push_back({static_cast<float>(x), static_cast<float>(224 - y - h), static_cast<float>(x + w),
                       static_cast<float>(224 - y), kind, 2});
    }
    int ListWord(const Board &b, uint32_t offset) {
        const size_t at = kBoxLists + offset;
        return at + 1 < b.program.size() ? static_cast<int16_t>(b.program[at] << 8 | b.program[at + 1]) : 0;
    }
    // A ship's or a shot's boxes, from its own lists
    void AddObject(const Board &b, std::vector<HitBox> &out, uint32_t object, HitBox::Kind kind) {
        for (uint32_t n = 0; n < 4; n++) {
            const uint32_t list = Word(b, object + kBoxes + n * 2);
            if (list < 0x8000) {
                Add(b, out, SWord(b, object + kAcross) + ListWord(b, list), SWord(b, object + kUp) + ListWord(b, list + 2),
                    ListWord(b, list + 4), ListWord(b, list + 6), kind);
            }
        }
    }

    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InGame(b) || (Byte(b, kOn) & 0x80) == 0) {
            return;
        }
        for (uint32_t n = 0; n < kMostTested; n++) {
            const uint32_t at = kTested + n * kTestedSize;
            if (Word(b, at) == 0xFFFF) {
                break;
            }
            const uint32_t object = 0x100000 | Word(b, at);
            const uint8_t flags = Byte(b, object + kFlags);
            if ((flags & 0xE0) == 0 || (flags & 0x0C) != 0) { // (gone since)
                continue;
            }
            const bool item = (flags & 0x80) != 0 && Word(b, object + kNext) >= 0xFF9C;
            const HitBox::Kind kind = item ? HitBox::Pickup : (flags & 0x40) != 0 ? ((flags & 0x80) != 0 ? HitBox::Body : HitBox::Ground)
                                      : (flags & 0x80) != 0 ? HitBox::Bullet : HitBox::Shot;
            for (uint32_t i = 0; i < 4; i++) {
                const uint32_t box = at + 2 + i * 8;
                Add(b, out, SWord(b, box), SWord(b, box + 2), Word(b, box + 4), Word(b, box + 6), kind);
            }
        }
        for (int side = 0; side < 2; side++) {
            const uint32_t ship = kShips[side];
            if (Byte(b, kPlaying + static_cast<uint32_t>(side)) != 1) {
                continue;
            }
            uint32_t shot = Word(b, ship + kNext);
            for (int n = 0; n < 64 && shot < 0x8000; n++) {
                const uint32_t object = 0x100000 | shot;
                if ((Byte(b, object + kFlags) & 0x80) != 0) {
                    AddObject(b, out, object, HitBox::Shot);
                }
                shot = Word(b, object + kNext);
            }
            if ((Byte(b, ship + kFlags) & 0x80) != 0 && Byte(b, ship + kSafe) == 0) {
                AddObject(b, out, ship, HitBox::Ship);
            }
        }
    }

    // A coin, Start, and the shot through what comes before the stage
    int UnseenTo(Board &b, int stage, bool toBoss) {
        if (b.frame >= (toBoss ? 45000u : 6000u)) {
            return -1;
        }
        if (Stage(b) == stage) {
            return !toBoss || BossOn(b) ? -1 : 0;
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
        f.stages = {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kIntroDonePc, "first stage's opening over", IntroDone);
                AddHook(kNextStagePc, "next stage", NextStage);
                AddHook(kHitPc, "ship hit", ShipHit<0>);
                AddHook(kHitNoShipsPc, "ship hit, no ships to lose", ShipHit<1>);
            }
        };
        f.stage = Stage;
        f.inStage = InStage;
        f.bossOn = BossOn;
        f.unseenTo = UnseenTo;
        f.invincible = [](Board &, bool) {}; // (the hooks of the ship hit do it)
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
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x4D7F, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C | 1u << 0x1D | 1u << 0x1E;
        g.soundtrack.twoParamCmds = 1u << 0x14; // (a bank's command and its voice, both)
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
