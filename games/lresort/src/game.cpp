// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Last Resort (1992, SNK): facts for the shoot-'em-up toolkit (runtime/shmup.h).
//
// Each address was found in the game's own 68000 code by the routine that uses it, and checked in its RAM as it plays.
//
// Work RAM base (a5) is 108000:
//   107DDC           the next entry of the section's list of enemies (16 bytes each, FFFFFFFF its end; 10414C where it is)
//   107DF6, 107DF8   the stage (0 to 4; 5 the ending) and its section (0 to 2), read where a stage starts (002BFE)
//   108028           bit 2: a stage is played; bit 4: its boss is beaten and the ships leave
//   108029           bits 0 and 1: who plays
//   108030, 108031   the ships each has left
// An object (80 bytes; those of the list from 100000 linked by +04, sorted by +08: 1 to 4 the players' own):
//   +00 its routine; +10 and +14 its x and y (up), words, with 1/65536 pixels after them; on the picture x across and
//   1F0 - y down; +1C its box, four words: how far it reaches right, left, up and down of there
//   +20 its strength (0: gone; FFFF: cannot be shot down), +22 what it takes from what it meets
//   +24 not 0: cannot be hit (and flashes)
// The ships are 104204 and 104284, and have besides:
//   +26 bits 0 and 1 its unit is there (free, or fixed to it); 4, 5 and 6 its weapon (homing missiles, laser, grenades);
//   +27 the controls held; +46 the charge (7F00 full); +60 the weapon's level (to 4); +64 its unit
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
    constexpr uint32_t kNextEnemy = 0x107DDC, kEnemyList = 0x10414C, kStageNow = 0x107DF6, kSection = 0x107DF8;
    constexpr uint32_t kFlags = 0x108028, kWhoPlays = 0x108029, kLives = 0x108030;
    constexpr uint32_t kShips[2] = {0x104204, 0x104284}, kObjects = 0x100000;
    constexpr int kStages = 5;
    constexpr uint64_t kBooted = 350;
    constexpr int kUnitWord = 60; // (Board::featureWords 60 and 61: this game's own)
    // In an object
    constexpr uint32_t kNext = 0x04, kKind = 0x08, kX = 0x10, kY = 0x14, kBox = 0x1C, kStrength = 0x20, kSafe = 0x24, kWeapon = 0x26,
                       kHeld = 0x27, kOwner = 0x28, kMade = 0x2C, kCharge = 0x46, kLevel = 0x60, kUnit = 0x64;

    constexpr uint32_t kStageStartPc = 0x002BFE;                               // a stage starts: its tables are looked up
    constexpr uint32_t kShipPc = 0x000F44;                                     // a ship's routine while it is played
    constexpr uint32_t kChargePc = 0x00146E;                                   // its charge
    constexpr uint32_t kShipLostPc = 0x0014E8, kShipKeptPc = 0x001544;         // whether it is lost, and its return if not
    constexpr uint32_t kTestShipsPc = 0x00A5CA, kNotMetPc = 0x00A640;          // the object in a4 against the ships, and "not met"
    constexpr uint32_t kTestShotsPc = 0x00A4EA;                                // the object in a4 against the players' own
    constexpr uint32_t kNewObjectPc = 0x00B342, kUnitRoutine = 0x00942C;       // a new object of routine a0; the unit's

    void SetLong(Board &b, uint32_t address, uint32_t value) {
        SetWord(b, address, static_cast<uint16_t>(value >> 16));
        SetWord(b, address + 2, static_cast<uint16_t>(value));
    }

    bool Playing(const Board &b) {
        return b.frame >= kBooted && Byte(b, kUserMode) == 2 && (Byte(b, kFlags) & 0x04) != 0 && (Byte(b, kWhoPlays) & 0x03) != 0;
    }
    int Stage(const Board &b) {
        const int stage = Word(b, kStageNow);
        return Playing(b) && stage < kStages ? stage : -1;
    }
    bool InStage(const Board &b) {
        return Stage(b) >= 0;
    }
    // The stage's boss: it comes once the last section's list of enemies is at its end
    bool BossOn(const Board &b) {
        const int stage = Stage(b);
        if (stage < 0 || Word(b, kSection) < (stage == 4 ? 1 : 2)) {
            return false;
        }
        const uint32_t next = Long(b, kEnemyList) + 16u * Word(b, kNextEnemy);
        return next >= 0x400 && next + 4 <= b.program.size() && b.program[next] == 0xFF && b.program[next + 1] == 0xFF;
    }
    bool ShipThere(const Board &b, int p) {
        const uint32_t routine = Long(b, kShips[p]);
        return Playing(b) && (Byte(b, kWhoPlays) >> p & 1) != 0 && routine == kShipPc;
    }

    bool StageStart(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = shmup::TargetStage(b);
        if (stage > 0 && stage < kStages && Byte(b, kUserMode) == 2 && Word(b, kStageNow) == 0) {
            SetWord(b, kStageNow, static_cast<uint16_t>(stage));
            SetWord(b, kSection, 0);
        }
        return false;
    }
    bool ShipLost(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        if (!shmup::Protected(b) || Byte(b, kUserMode) != 2) {
            return false;
        }
        c.pc = kShipKeptPc;
        return true;
    }
    // (while the button is held: let go of, it would be spent every frame)
    bool Charge(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (shmup::FullCharge(b) && Byte(b, kUserMode) == 2 && (Byte(b, c.a[4] + kHeld) & 0x10)) {
            SetWord(b, c.a[4] + kCharge, 0x7F00);
        }
        return false;
    }
    // Its unit, with Max power: made as the item that brings it does (009346), a new object fixed to the ship. MaxPower asks
    // for one (kUnitWord: 1); the ship's routine calls for it here (2) and comes back to put it in its place
    bool ShipPlayed(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const uint32_t ship = c.a[4] & 0xFFFFFF;
        uint32_t &asked = b.featureWords[kUnitWord + (ship == kShips[1] ? 1 : 0)];
        if (asked == 1) {
            asked = 2;
            c.a[7] -= 4;
            SetLong(b, c.a[7], kShipPc);
            c.a[0] = kUnitRoutine;
            c.d[0] = 1;
            c.pc = kNewObjectPc;
            return true;
        }
        if (asked == 2) {
            asked = 0;
            const uint32_t made = Long(b, ship + kMade) & 0xFFFFFF;
            if (Long(b, made) == kUnitRoutine && (Long(b, made + kOwner) & 0xFFFFFF) == ship) { // (none, with no room left)
                SetLong(b, ship + kUnit, made);
                SetByte(b, ship + kWeapon, static_cast<uint8_t>(Byte(b, ship + kWeapon) | 0x02));
            }
        }
        return false;
    }
    void MaxPower(Board &b) {
        for (int p = 0; p < 2; p++) {
            if (!ShipThere(b, p)) {
                continue;
            }
            const uint8_t weapon = Byte(b, kShips[p] + kWeapon);
            if (!(weapon & 0x03)) {
                b.featureWords[kUnitWord + p] = 1;
            }
            if (!(weapon & 0x70)) {
                SetByte(b, kShips[p] + kWeapon, static_cast<uint8_t>(weapon | 0x20));
            }
            if (Word(b, kShips[p] + kLevel) < 4) {
                SetWord(b, kShips[p] + kLevel, 4);
            }
        }
    }
    void InfiniteShips(Board &b) {
        for (int p = 0; p < 2; p++) {
            if (Playing(b) && (Byte(b, kWhoPlays) >> p & 1) && Byte(b, kLives + static_cast<uint32_t>(p)) < 2) {
                SetByte(b, kLives + static_cast<uint32_t>(p), 2);
            }
        }
    }

    bool BoxOf(const Board &b, uint32_t object, HitBox::Kind kind, HitBox &box) {
        const uint32_t at = Long(b, object + kBox);
        if (at < 0x400 || at + 8 > b.program.size()) {
            return false;
        }
        auto reach = [&](uint32_t n) { return static_cast<int16_t>(b.program[at + n] << 8 | b.program[at + n + 1]); };
        const int x = SWord(b, object + kX), y = 0x1F0 - SWord(b, object + kY);
        const int x0 = x - reach(2), x1 = x + reach(0), y0 = y - reach(4), y1 = y + reach(6);
        if (x1 <= x0 || y1 <= y0 || x1 <= 0 || x0 >= 320 || y1 <= 0 || y0 >= 224) {
            return false;
        }
        box = {static_cast<float>(x0), static_cast<float>(y0), static_cast<float>(x1), static_cast<float>(y1), kind, 2};
        return true;
    }

    // What was tested in each of the last frames, where it was then (what has hit a ship is gone when the frame ends), by the
    // frame's number as the board counts it after it
    struct Tested {
        uint64_t frame = 0;
        struct One {
            uint32_t object, routine;
            bool ships;
            HitBox box;
        };
        std::vector<One> boxes;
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
    // (tested against the ships alone and not to be shot down: a bullet; against the players' shots alone: Ground)
    void Note(const Board &b, uint32_t object, bool ships) {
        Tested &t = TestedNow(b);
        HitBox box{};
        const bool shootable = Word(b, object + kStrength) != 0xFFFF;
        if (!BoxOf(b, object, ships ? shootable ? HitBox::Body : HitBox::Bullet : HitBox::Ground, box)) {
            return;
        }
        for (Tested::One &one : t.boxes) {
            if (one.object == object) {
                one.box.kind = one.ships == ships ? box.kind : HitBox::Body;
                return;
            }
        }
        t.boxes.push_back({object, Long(b, object), ships, box});
    }
    bool TestShips(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        Note(b, c.a[4] & 0xFFFFFF, true);
        if (shmup::Protected(b) && Byte(b, kUserMode) == 2) {
            c.pc = kNotMetPc;
            return true;
        }
        return false;
    }
    bool TestShots(M68K &c) {
        Note(static_cast<Board &>(c.bus), c.a[4] & 0xFFFFFF, false);
        return false;
    }

    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!Playing(b)) {
            return;
        }
        // (slowed down, a step of the game takes two or three frames, its tests spread over them: what was tested in the
        // last ones and is still there)
        std::vector<uint32_t> shown;
        for (uint64_t back = 0; back < 3 && back <= b.frame; back++) {
            const Tested &t = g_tested[(b.frame - back) % std::size(g_tested)];
            if (t.frame + back != b.frame) {
                continue;
            }
            for (const Tested::One &one : t.boxes) {
                const bool there = back == 0 || (Long(b, one.object) == one.routine && Word(b, one.object + kStrength) != 0);
                if (there && std::find(shown.begin(), shown.end(), one.object) == shown.end()) {
                    shown.push_back(one.object);
                    out.push_back(one.box);
                }
            }
        }
        HitBox box{};
        uint32_t object = kObjects;
        for (int n = 0; n < 128; n++) {
            const uint16_t kind = Word(b, object + kKind);
            if (kind < 1 || kind > 4) {
                break;
            }
            if (Word(b, object + kStrength) != 0 && BoxOf(b, object, HitBox::Shot, box)) {
                out.push_back(box);
            }
            object = 0x100000 | Word(b, object + kNext);
        }
        for (int p = 0; p < 2; p++) {
            if (ShipThere(b, p) && Word(b, kShips[p] + kSafe) == 0 && BoxOf(b, kShips[p], HitBox::Ship, box)) {
                out.push_back(box);
            }
        }
    }

    // Start, then button A through what comes before the game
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
        if (Byte(b, kUserMode) != 2) {
            return t < 4 ? static_cast<int>(kUnseenStart) : 0;
        }
        return t < 4 ? static_cast<int>(kInButton1) : 0;
    }

    shmup::Facts Facts() {
        shmup::Facts f;
        f.stages = {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kStageStartPc, "stage starts", StageStart);
                AddHook(kShipPc, "ship played", ShipPlayed);
                AddHook(kChargePc, "charge", Charge);
                AddHook(kShipLostPc, "ship lost", ShipLost);
                AddHook(kTestShipsPc, "ships tested", TestShips);
                AddHook(kTestShotsPc, "shots tested", TestShots);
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
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Bullet) | (1u << HitBox::Body) | (1u << HitBox::Shot) | (1u << HitBox::Ground);
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = shmup::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x5332, 0x00, 0, 0, 0x20, 0x0A, 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
