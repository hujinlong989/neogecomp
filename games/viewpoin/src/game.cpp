// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Viewpoint (1992, Sammy, Aicom): facts for the shoot-'em-up toolkit (runtime/shmup.h).
//
// Each address was found in the game's own 68000 code by the routine that uses it, and checked in its RAM as it plays.
//
// Work RAM base (a6) is 108000:
//   108000           what the program is doing (4: a game is played)
//   10800E, 108012   the stage (1 to 6; 0 what comes before the first, 8 the ending) and its section. A new game takes
//   them from 100090 and 100091 (002C06 for one player, 0037E2 for the second as they join)
//   108A12           how far along the stage is
//   108D3C, 109090   the ships
// Everything is on a slanted ground: x (+16) goes up and to the right of the picture and y (+18) down and to the right,
// both in 1/16 pixels; +06 and +08 are where that is on the picture (x + y, and half of x - y).
// A ship (the first bit of a byte is bit 0):
//   +00 bit 4: can be hit; +3C what it does (0C: it is played, 14: it is lost); +38 and +3A half its box's sides
//   +52 the bombs it holds and +53 to +55 the kind of each; +59 bit 5: its shot charges sooner
//   +57 and +5A the charge: how far it goes, a quarter of it, and how far it is; +5C the ships left
//   +F2 and +13C its two satellites (made by the item, 00A6E2), +24C its shield
// An object that is met: +38 half its box's sides, or (its top bit set) where its boxes are: how many, then four words for
// each: how far it is from the object's x and y, and half its sides. The enemies are 48 of 80 (hex) bytes from 109CFE: +42
// not 0 if one is there, +3E its strength, +01 bit 2 for a boss; 48 more from 10B4FE are parts and items. The bullets
// are 32 of 40 from 10CCFE: +3C not 0 if one is there
#include "../../../runtime/native68k.h"
#include "../../../runtime/shmup.h"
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
    constexpr uint32_t kDoing = 0x108000, kStageNow = 0x10800E, kAlong = 0x108A12;
    constexpr uint32_t kShips[2] = {0x108D3C, 0x109090};
    constexpr uint32_t kEnemies = 0x109CFE, kEnemySize = 0x80, kBullets = 0x10CCFE;
    constexpr int kStages = 6, kEnemyCount = 0x30;
    constexpr uint64_t kBooted = 350;
    constexpr int kSatellitesWord = 60, kBombsWord = 62; // (Board::featureWords 60 to 62: this game's own)
    constexpr float kGround = 172.0f; // (where x - y is 0, down the picture)
    // In an object
    constexpr uint32_t kX = 0x16, kY = 0x18, kBox = 0x38, kState = 0x3C, kStrength = 0x3E, kThere = 0x42;
    // ... and a ship
    constexpr uint32_t kBombs = 0x52, kMarks = 0x59, kCharge = 0x5A, kLives = 0x5C, kSatellites = 0xF2;

    constexpr uint32_t kNewGamePc = 0x002C12, kJoinPc = 0x0037EE;       // the stage and section are in d0 and d1
    constexpr uint32_t kShipsPc = 0x0088F6;                             // the ships' turn, once a frame
    constexpr uint32_t kMakeSatellitesPc = 0x00A6E2;                    // the item's: for the ship d0 says, at a5
    constexpr uint32_t kChargePc = 0x00A458;                            // the charge against its top (d4), as it grows
    constexpr uint32_t kBombUsedPc = 0x00AB04, kBombKeptPc = 0x00AB2A;  // a bomb is taken from those held, and its return
    constexpr uint32_t kHitPc = 0x00AD46, kNotHitPc = 0x00AE94;         // a ship is hit, and "nothing happened"
    constexpr uint32_t kTestBodyPc = 0x00B73E, kTestBulletPc = 0x00BB46, kTestItemPc = 0x00BACE; // the object in a0 is tested

    void SetLong(Board &b, uint32_t address, uint32_t value) {
        SetWord(b, address, static_cast<uint16_t>(value >> 16));
        SetWord(b, address + 2, static_cast<uint16_t>(value));
    }

    bool Playing(const Board &b) {
        return b.frame >= kBooted && Byte(b, kUserMode) == 2 && Word(b, kDoing) == 4;
    }
    int Stage(const Board &b) {
        const int stage = Word(b, kStageNow);
        return Playing(b) && stage >= 1 && stage <= kStages ? stage - 1 : -1;
    }
    bool ShipThere(const Board &b, int p) {
        return Playing(b) && Word(b, kShips[p] + kState) == 0x0C;
    }
    // (from READY on; while a ship is lost and the next one comes too)
    bool InStage(const Board &b) {
        return Stage(b) >= 0 && (ShipThere(b, 0) || ShipThere(b, 1));
    }
    // The places a ship lost in the stage starts again from, after its beginning: how far along it each is, up to 7FFF
    std::vector<int> Places(const Board &b, int stage) {
        auto read = [&](uint32_t at) { return at + 2 <= b.program.size() ? static_cast<uint32_t>(b.program[at] << 8 | b.program[at + 1]) : 0xFFFFu; };
        auto address = [&](uint32_t at) { return read(at) << 16 | read(at + 2); };
        const uint32_t table = address(address(0x80004 + 4 * static_cast<uint32_t>(stage)) + 10); // (00643E)
        std::vector<int> places;
        while (table && places.size() < 7 && read(table + 2 * static_cast<uint32_t>(places.size())) < 0x7FFF) {
            places.push_back(static_cast<int>(read(table + 2 * static_cast<uint32_t>(places.size()))));
        }
        return places;
    }
    // A boss is marked as one, or (stages 2, 3 and 6, whose boss changes as it is beaten) far stronger than any other enemy
    // and past the last of those places. Stage 5 is a boss at each
    bool BossOn(const Board &b) {
        const int stage = Stage(b);
        if (stage < 0) {
            return false;
        }
        const std::vector<int> places = Places(b, stage + 1);
        const bool last = stage == 4 || places.empty() || Word(b, kAlong) >= places.back();
        for (int i = 0; i < 2 * kEnemyCount && last; i++) {
            const uint32_t enemy = kEnemies + static_cast<uint32_t>(i) * kEnemySize;
            const int strength = Word(b, enemy + kStrength);
            if (Byte(b, enemy + kThere) != 0 && ((i < kEnemyCount && (Byte(b, enemy + 1) & 0x04)) || (strength >= 0x300 && strength < 0xFFF0))) {
                return true;
            }
        }
        return false;
    }
    bool NewGame(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        const int stage = std::max(0, shmup::TargetStage(b));
        if (stage > 0 && stage < kStages) {
            c.d[0] = static_cast<uint32_t>(stage + 1);
            c.d[1] = 0;
        }
        // (straight to the boss: from the last section, where a ship lost there starts again; those of stage 5 are a boss each)
        if (shmup::ToBoss(b) && stage < kStages && stage != 4) {
            c.d[0] = static_cast<uint32_t>(stage + 1);
            c.d[1] = static_cast<uint32_t>(Places(b, stage + 1).size());
        }
        return false;
    }
    bool Hit(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        if (!shmup::Protected(b) || !Playing(b)) {
            return false;
        }
        c.pc = kNotHitPc;
        return true;
    }
    bool Charge(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (shmup::FullCharge(b) && Playing(b)) {
            SetWord(b, (c.a[5] & 0xFFFFFF) + kCharge, static_cast<uint16_t>(c.d[4]));
        }
        return false;
    }
    bool BombUsed(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        if (!b.featureWords[kBombsWord] || !Playing(b)) {
            return false;
        }
        c.pc = kBombKeptPc;
        return true;
    }
    void InfiniteBombs(Board &b) {
        b.featureWords[kBombsWord] = 1;
        for (uint32_t ship : kShips) {
            if (Playing(b) && Word(b, ship + kState) == 0x0C && Byte(b, ship + kBombs) == 0) {
                SetLong(b, ship + kBombs, 0x03020301); // (as a new ship's)
            }
        }
    }
    // With Max power, the satellites made as the item does. MaxPower asks for them (kSatellitesWord: 1), and the ships' turn
    // calls for them here
    bool ShipsTurn(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        for (int p = 0; p < 2; p++) {
            uint32_t &asked = b.featureWords[kSatellitesWord + p];
            if (asked) {
                asked = 0;
                if (ShipThere(b, p)) {
                    c.a[7] -= 4;
                    SetLong(b, c.a[7], kShipsPc);
                    c.a[5] = kShips[p];
                    c.d[0] = p ? 0xFFFFFFFFu : 0u;
                    c.pc = kMakeSatellitesPc;
                    return true;
                }
            }
        }
        return false;
    }
    void MaxPower(Board &b) {
        for (int p = 0; p < 2; p++) {
            if (!ShipThere(b, p)) {
                continue;
            }
            if (Word(b, kShips[p] + kSatellites + kState) == 0) {
                b.featureWords[kSatellitesWord + p] = 1;
            }
            SetByte(b, kShips[p] + kMarks, static_cast<uint8_t>(Byte(b, kShips[p] + kMarks) | 0x20));
        }
    }
    void InfiniteShips(Board &b) {
        for (uint32_t ship : kShips) {
            if (Playing(b) && Word(b, ship + kState) == 0x0C && Word(b, ship + kLives) < 2) {
                SetWord(b, ship + kLives, 2);
            }
        }
    }

    // What was tested in each of the last frames (an enemy is every other one), by the frame's number as the board counts it
    // after it. A box is read where its object is as the frame ends
    struct Tested {
        uint64_t frame = 0;
        struct One {
            uint32_t object, box;
            HitBox::Kind kind;
        };
        std::vector<One> all;
    } g_tested[8];
    Tested &TestedNow(const Board &b) {
        return g_tested[(b.frame + 1) % std::size(g_tested)];
    }
    // (before each frame: one run again, by run-ahead or online, is tested anew)
    void NothingTested(Board &b) {
        b.featureWords[kBombsWord] = 0;
        Tested &t = TestedNow(b);
        t.frame = b.frame + 1;
        t.all.clear();
    }
    void Note(M68K &c, HitBox::Kind kind) {
        const Board &b = static_cast<Board &>(c.bus);
        const uint32_t object = c.a[0] & 0xFFFFFF;
        TestedNow(b).all.push_back({object, Long(b, object + kBox), kind});
    }
    bool TestBody(M68K &c) {
        Note(c, HitBox::Body);
        return false;
    }
    bool TestBullet(M68K &c) {
        Note(c, HitBox::Bullet);
        return false;
    }
    bool TestItem(M68K &c) {
        Note(c, HitBox::Pickup);
        return false;
    }

    // Half its sides hx and hy about x and y, where the ground is on the picture
    void Put(int x, int y, int hx, int hy, HitBox::Kind kind, std::vector<HitBox> &out) {
        if (hx <= 0 || hy <= 0) {
            return;
        }
        const float cx = static_cast<float>(x + y) / 16.0f, cy = kGround - static_cast<float>(x - y) / 32.0f;
        const float w = static_cast<float>(hx + hy) / 16.0f, h = w / 2;
        HitBox box{cx - w, cy - h, cx + w, cy + h, kind, 2};
        box.slant = static_cast<float>(hx) / static_cast<float>(hx + hy);
        if (box.x1 > 0 && box.x0 < 320 && box.y1 > 0 && box.y0 < 224) {
            out.push_back(box);
        }
    }
    void PutBoxes(const Board &b, uint32_t object, HitBox::Kind kind, std::vector<HitBox> &out) {
        const int x = SWord(b, object + kX), y = SWord(b, object + kY);
        const uint32_t box = Long(b, object + kBox);
        if (!(box & 0x80000000u)) {
            Put(x, y, static_cast<int>(box >> 16), static_cast<int>(box & 0xFFFF), kind, out);
            return;
        }
        const uint32_t at = box & 0xFFFFFF;
        auto word = [&](uint32_t from) { return from + 2 <= b.program.size() ? static_cast<int16_t>(b.program[from] << 8 | b.program[from + 1]) : 0; };
        const int count = word(at);
        for (int i = 0; i < std::min(count, 32); i++) {
            const uint32_t one = at + 2 + static_cast<uint32_t>(i) * 8;
            Put(x + word(one), y + word(one + 2), word(one + 4), word(one + 6), kind, out);
        }
    }

    bool There(const Board &b, const Tested::One &one) {
        return Long(b, one.object + kBox) == one.box && (one.object >= kBullets ? Byte(b, one.object + kState) : Byte(b, one.object + kThere)) != 0;
    }
    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!Playing(b)) {
            return;
        }
        // (the game takes a step every other frame, and tests half of its objects in each)
        std::vector<uint32_t> shown;
        for (uint64_t back = 0; back < 4; back++) {
            const Tested &t = g_tested[(b.frame - back) % std::size(g_tested)];
            for (const Tested::One &one : t.all) {
                if (t.frame + back == b.frame && There(b, one) && std::find(shown.begin(), shown.end(), one.object) == shown.end()) {
                    shown.push_back(one.object);
                    PutBoxes(b, one.object, one.kind, out);
                }
            }
        }
        auto list = [&](uint32_t from, uint32_t size, int count) {
            for (int i = 0; i < count; i++) {
                const uint32_t shot = from + static_cast<uint32_t>(i) * size;
                if (Byte(b, shot) & 0x10) {
                    PutBoxes(b, shot, HitBox::Shot, out);
                }
            }
        };
        for (uint32_t ship : kShips) {
            list(ship + kSatellites, 0x4A, 2);
        }
        list(0x109848, 0x42, 0x12);
        list(0x1093E6, 0x46, 0x10);
        for (int p = 0; p < 2; p++) {
            if (ShipThere(b, p) && (Byte(b, kShips[p]) & 0x10)) {
                PutBoxes(b, kShips[p], HitBox::Ship, out);
            }
        }
    }

    // Start, then button A through what comes before the game
    int UnseenTo(Board &b, int /*stage*/, bool toBoss) {
        if (b.frame >= (toBoss ? 30000 : 6000)) {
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
        f.stages = {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kNewGamePc, "new game", NewGame);
                AddHook(kJoinPc, "player joins", NewGame);
                AddHook(kShipsPc, "ships' turn", ShipsTurn);
                AddHook(kChargePc, "charge", Charge);
                AddHook(kBombUsedPc, "bomb used", BombUsed);
                AddHook(kHitPc, "ship hit", Hit);
                AddHook(kTestBodyPc, "enemy tested", TestBody);
                AddHook(kTestBulletPc, "bullet tested", TestBullet);
                AddHook(kTestItemPc, "item tested", TestItem);
            }
        };
        f.stage = Stage;
        f.inStage = InStage;
        f.bossOn = BossOn;
        f.unseenTo = UnseenTo;
        f.invincible = [](Board &b, bool) { NothingTested(b); };
        f.infiniteShips = InfiniteShips;
        f.infiniteBombs = InfiniteBombs;
        f.maxPower = MaxPower;
        f.fullCharge = true;
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Bullet) | (1u << HitBox::Body) | (1u << HitBox::Shot) | (1u << HitBox::Pickup);
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = shmup::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x9E47, 0x00, 0, 0, 0x20, 0x0A, 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
