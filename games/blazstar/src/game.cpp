// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Blazing Star (1998, Yumekobo): facts for the shoot-'em-up toolkit (runtime/shmup.h).
//
// Work RAM notes (found from RAM logs of scripted games, checked in the game's 68000 code). Each pair is player 1's and
// player 2's:
//   0x101B60, 61 (u8)   : bit 7 = in the game, bit 1 = choosing a ship, or out of them (the continue), bit 0 = just hit
//   0x101B62, 63 (u8)   : the ship, 0..5 (0x101B78 is always 3 for the third, Peplos)
//   0x101B64, 68 (u32)  : the ship's object, as the hit test takes it
//   0x101B78, 7A (u16)  : shot power, 0..3 (0x00F0F6 stops it at 3; a ship lost takes one, 0x007A96)
//   0x101B7C, 7E (u16)  : how far the shot is charged; how far it can be is by the power (0x0085F2: 60, A0, E0, 120)
//   0x101B9C, 9E (u16)  : frames a new ship cannot be hit (0x007F10)
//   0x101BA0, A2 (u16)  : ships in reserve (0x007AE4)
//   0x101C62 (u16)      : FFFF once a stage has been set up (0x0574D8)
//   0x101C84 (u16)      : FFFF once the stage is over
//   0x101C86 (u16)      : the stage, 0..6
//   0x101C92 (u16)      : how hard the game plays (it rises as one plays and falls with each ship lost)
//   0x102348 (u16)      : not 0 in the attract mode's demonstration
//   0x1023A8 (u16)      : the boss's timer: 0 = none, 1 = shown and still, 2 = running (0x058124)
//   0x103800, 0x104400  : 48 objects each: the player's ship (the first), its options and its shots
//   0x105000            : 40 objects, what a shot can hit
//   0x105A00            : 70 objects: bullets, items, explosions
//     an object (0x40 bytes): +0x00 (u16) what it is, 0 = none; +0x02 (u8) its step; +0x04 (u8) bit 0 = was hit, bit 1 =
//     cannot be; +0x08, +0x0C (s32) its place down and across, 0x200 the screen's edge, in 1/65536 of a pixel; +0x24, +0x26
//     (s16) its box's middle from there, down and across; +0x28, +0x2A (s16) half its height and half its width
//   The tests: 0x04F97C = the ships and their shots against 0x105000's, the even ones a frame and the odd ones the next (so
//   whatever can be shot can also be flown into: there are no Ground enemies); 0x04FAE4 = the object in a0 against the ships
//   (and, not having met one, what shields them: 0x109C0E); 0x04FC1E = only the ships (the items).
// There is no bomb in this game: the shoot-'em-ups' Infinite bombs is left out, and it has Full charge.
#include "../../../runtime/native68k.h"
#include "../../../runtime/shmup.h"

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

    constexpr uint32_t kPlayers = 0x101B60, kShip = 0x101B64, kPower = 0x101B78, kShips = 0x101BA0;
    constexpr uint32_t kStageSetUp = 0x101C62, kStageOver = 0x101C84, kStage = 0x101C86, kRank = 0x101C92;
    constexpr uint32_t kDemo = 0x102348, kBossTimer = 0x1023A8;
    constexpr uint32_t kTeam[2] = {0x103800, 0x104400}, kTargets = 0x105000;
    constexpr uint32_t kObject = 0x40;
    constexpr int kTeamSize = 48, kTargetCount = 40, kStages = 7;
    constexpr uint16_t kFullPower = 3;
    // (the BIOS's check of the RAM is over by then, and nothing here is the game's before)
    constexpr uint64_t kBooted = 350;

    constexpr uint32_t kNewGamePc = 0x057206;   // a new game: the ships are chosen, its first stage (0) is next
    constexpr uint32_t kShipHitPc = 0x007FAA;   // the ship in a0 was hit (or is in a wall)
    constexpr uint32_t kShipSafePc = 0x007FA0;  // the same routine's end for one that was not
    constexpr uint32_t kShipShownPc = 0x007F84; // and where it goes on from the test of the walls
    constexpr uint32_t kChargePc = 0x008314;    // d7 = the charge with this frame's added, d6 = how far it can go
    constexpr uint32_t kTestShipsPc = 0x04FAE4, kTestItemPc = 0x04FC1E;

    bool Playing(const Board &b, int side) {
        return b.frame >= kBooted && Word(b, kDemo) == 0 && (Byte(b, kPlayers + static_cast<uint32_t>(side)) & 0x82) == 0x80;
    }
    bool InStage(const Board &b) {
        return (Playing(b, 0) || Playing(b, 1)) && Word(b, kStageSetUp) != 0 && Word(b, kStageOver) == 0;
    }
    int Stage(const Board &b) {
        const int stage = Word(b, kStage);
        return InStage(b) && stage < kStages ? stage : -1;
    }
    // "WATCH OUT!" is over and the boss's minute is on the screen
    bool BossOn(const Board &b) {
        return InStage(b) && Word(b, kBossTimer) != 0;
    }

    // The stage chosen, and how hard the game plays there: as the game's own SELECT A STAGE (0x062254) sets them
    bool NewGame(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = shmup::TargetStage(b);
        if (stage > 0 && stage < kStages) {
            SetWord(b, kStage, static_cast<uint16_t>(stage));
            SetWord(b, kRank, std::max<uint16_t>(static_cast<uint16_t>(stage * 0x1500 + 0x4000), Word(b, kRank)));
        }
        return false;
    }
    bool ShipHit(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (!shmup::Protected(b) || Word(b, kDemo) != 0) {
            return false;
        }
        const uint32_t state = c.a[0] + 4;
        const bool hit = (Byte(b, state) & 1) != 0;
        SetByte(b, state, static_cast<uint8_t>(Byte(b, state) & ~1));
        c.pc = hit ? kShipSafePc : kShipShownPc;
        return true;
    }
    bool Charge(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        if (shmup::FullCharge(b) && Word(b, kDemo) == 0) {
            c.d[7] = (c.d[7] & 0xFFFF0000u) | (c.d[6] & 0xFFFFu);
        }
        return false;
    }

    // The game gives the sound board time by counting (a dbra to itself): 03 starts the sound driver again, which takes
    // it 50,000 of its cycles, and the 07 after it is lost if it comes sooner, with every song and effect from then on.
    // With a faster 68000 (the Slowdown feature) each round still takes what it takes on the board
    bool SoundWait(M68K &c) {
        constexpr uint64_t kRound = 10; // (a dbra that goes back)
        const int speed = static_cast<Board &>(c.bus).cpuSpeed;
        const uint32_t left = c.d[0] & 0xFFFF;
        if (speed <= 1 || left == 0) {
            return false; // (the board's own speed, or the last round: the game's code)
        }
        // (the round whole, the PC where it was: time added to the game's own would be added again when it runs out here)
        c.d[0] = (c.d[0] & 0xFFFF0000u) | (left - 1);
        c.cycles += kRound * static_cast<uint64_t>(speed);
        return true;
    }

    void InfiniteShips(Board &b) {
        for (int side = 0; side < 2; side++) {
            const uint32_t ships = kShips + static_cast<uint32_t>(side) * 2;
            if (Playing(b, side) && InStage(b) && Word(b, ships) < 2) {
                SetWord(b, ships, 2);
            }
        }
    }
    void MaxPower(Board &b) {
        for (int side = 0; side < 2; side++) {
            const uint32_t power = kPower + static_cast<uint32_t>(side) * 2;
            if (Playing(b, side) && InStage(b) && Word(b, power) < kFullPower) {
                SetWord(b, power, kFullPower);
            }
        }
    }

    // An object's box on the screen
    bool BoxOf(const Board &b, uint32_t object, HitBox::Kind kind, HitBox &box) {
        const int y = SWord(b, object + 0x08) + SWord(b, object + 0x24) - 0x200 - 16;
        const int x = SWord(b, object + 0x0C) + SWord(b, object + 0x26) - 0x200;
        const int h = SWord(b, object + 0x28), w = SWord(b, object + 0x2A);
        // (two things meet when their middles are less than their halves' sum apart)
        if (h <= 0 || w <= 0 || x + w <= 0 || x - w >= 320 || y + h <= 0 || y - h >= 224) {
            return false;
        }
        box = {static_cast<float>(x - w), static_cast<float>(y - h), static_cast<float>(x + w), static_cast<float>(y + h), kind, 2};
        return true;
    }

    // What was tested against the ships in each of the last frames, where it was then (what has hit one is gone when the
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
    void Keep(const Board &b, uint32_t object, HitBox::Kind kind) {
        HitBox box{};
        if (BoxOf(b, object, kind, box)) {
            TestedNow(b).boxes.push_back(box);
        }
    }
    bool TestShips(M68K &c) {
        const uint32_t object = c.a[0] & 0xFFFFFF;
        if (object < kTargets || object >= kTargets + kTargetCount * kObject) { // (the targets are shown anyway)
            Keep(static_cast<Board &>(c.bus), object, HitBox::Bullet);
        }
        return false;
    }
    // (0x04FAE4 begins with it too: its return address says so)
    bool TestItem(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        if (Long(b, c.a[7]) != kTestShipsPc + 4) {
            Keep(b, c.a[0] & 0xFFFFFF, HitBox::Pickup);
        }
        return false;
    }

    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (b.frame < kBooted || Word(b, kStageSetUp) == 0) {
            return;
        }
        HitBox box{};
        for (int i = 0; i < kTargetCount; i++) {
            const uint32_t object = kTargets + static_cast<uint32_t>(i) * kObject;
            if (Word(b, object) != 0 && (Byte(b, object + 4) & 2) == 0 && BoxOf(b, object, HitBox::Body, box)) {
                out.push_back(box);
            }
        }
        for (const uint32_t team : kTeam) {
            for (int i = 1; i < kTeamSize; i++) {
                const uint32_t object = team + static_cast<uint32_t>(i) * kObject;
                if (Word(b, object) != 0 && (Byte(b, object + 4) & 2) == 0 && BoxOf(b, object, HitBox::Shot, box)) {
                    out.push_back(box);
                }
            }
        }
        if (const Tested &t = g_tested[b.frame % std::size(g_tested)]; t.frame == b.frame) {
            out.insert(out.end(), t.boxes.begin(), t.boxes.end());
        }
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t ship = Long(b, kShip + side * 4);
            if (ship == kTeam[side] && (Byte(b, kPlayers + side) & 0x82) == 0x80 && Word(b, ship) != 0 && BoxOf(b, ship, HitBox::Ship, box)) {
                out.push_back(box);
            }
        }
    }

    // A coin, Start, and the first ship at the select screen (button A through all of it)
    int UnseenTo(Board &b, int /*stage*/, bool toBoss) {
        if (b.frame >= (toBoss ? 20000 : 4000)) {
            return -1;
        }
        if (InStage(b)) {
            return !toBoss || BossOn(b) ? -1 : 0;
        }
        if (b.frame < kBooted) {
            return 0;
        }
        const uint64_t t = (b.frame - kBooted) % 40;
        if ((Byte(b, kPlayers) & 0x80) == 0) { // (bit 1 is set too while a ship is being chosen)
            return t < 4 ? kUnseenCoin : t >= 16 && t < 20 ? kUnseenStart : 0;
        }
        return t % 20 < 4 ? static_cast<int>(kInButton1) : 0;
    }

    shmup::Facts Facts() {
        shmup::Facts f;
        f.stages = {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6", "Stage 7"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kNewGamePc, "new game", NewGame);
                AddHook(kShipHitPc, "ship hit", ShipHit);
                AddHook(kChargePc, "charge", Charge);
                AddHook(kTestShipsPc, "ships tested", TestShips);
                AddHook(kTestItemPc, "item tested", TestItem);
                // (the sound's waits, every one in the program)
                AddHook(0x04AC7C, "sound wait", SoundWait);
                AddHook(0x05538C, "sound wait", SoundWait);
                AddHook(0x062D7E, "sound wait", SoundWait);
                AddHook(0x06756C, "sound wait", SoundWait);
                AddHook(0x0675AA, "sound wait", SoundWait);
                AddHook(0x0676D4, "sound wait", SoundWait);
                AddHook(0x067942, "sound wait", SoundWait);
                AddHook(0x069268, "sound wait", SoundWait);
                AddHook(0x0692EE, "sound wait", SoundWait);
                AddHook(0x069306, "sound wait", SoundWait);
                AddHook(0x06932A, "sound wait", SoundWait);
                AddHook(0x06933A, "sound wait", SoundWait);
            }
        };
        f.stage = Stage;
        f.inStage = InStage;
        f.bossOn = BossOn;
        f.unseenTo = UnseenTo;
        f.invincible = [](Board &b, bool) { NothingTested(b); };
        f.infiniteShips = InfiniteShips;
        f.maxPower = MaxPower;
        f.fullCharge = true;
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Bullet) | (1u << HitBox::Body) | (1u << HitBox::Shot) |
                     (1u << HitBox::Pickup);
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = shmup::MakeGame(Facts());
        // (SNK's driver as Yumekobo had it: the commands' types at 0x5C50 in M1, 0x20 the first song, 0x5F silence; a byte
        // follows commands 10, 14, 18 and 19, and 0A, the fade)
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x5C50, 0x00, 0, 0, 0x5F, 0x0A, 1u << 0x10 | 1u << 0x14 | 1u << 0x18 | 1u << 0x19};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        return g;
    }();
    return game;
}

} // namespace neogecomp
