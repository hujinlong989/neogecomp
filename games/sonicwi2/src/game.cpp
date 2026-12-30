// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Aero Fighters 2 (Video System, 1994): facts for the shoot-'em-up toolkit (runtime/shmup.h).
//
// Each address here was found in this game's own 68000 code by the routine that uses it, and checked in its RAM as it
// plays:
//   10E412, 10E474  each player: the object of its ship (a long, 0 when there is none), +2C its ships in reserve
//                   (FFFF: it is not playing), +30 its shot's power (0 to 3), +32 the time left at the highest, set from
//                   +1C (02BA14), +44 its bombs (6 at most: 02BA66)
//   10E410          the stages begun, less one (FFFF before the first; counted on at 02DC12): ten, then ten more, harder
//   10E526          the place in the order of the stages' places (one of eight orders, by chance: 02B6F2)
//   10E5D6          not 0 once a stage's boss is beaten: the ship leaves (024658)
//   10E3CE..10E3FE  the lists of objects (each a long: where the list's head is; its first object, and in each object the
//                   next; +0C 0: none), the hit tests 0068B6, 0069F4, 006580 and 006660 go by them
//   an object:      +0C bit 6 not tested, +24 its marks (04 the ship cannot be hit, 05 an enemy that cannot, 08 hit),
//                   +32 its height (upwards), +34 its place across, +46 its boxes (a long), +4B how many
#include "../../../runtime/native68k.h"
#include "../../../runtime/shmup.h"
#include "ngcd.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using shmup::Byte;
    using shmup::Long;
    using shmup::SetByte;
    using shmup::SetWord;
    using shmup::SWord;
    using shmup::Word;

    constexpr uint32_t kPlayer1 = 0x10E412, kPlayerSpace = 0x62;
    constexpr uint32_t kShips = 0x2C, kPower = 0x30, kPowerTime = 0x32, kPowerFor = 0x1C, kBombs = 0x44;
    constexpr uint32_t kStagesBegun = 0x10E410, kPlaceInOrder = 0x10E526, kStageWon = 0x10E5D6;
    constexpr uint32_t kUserMode = 0x10FDAF; // (BIOS_USER_MODE: 2 a game, 1 its title and demo)
    constexpr uint32_t kP1Active = 0x10FDB6;
    // The lists' heads
    constexpr uint32_t kShipList = 0x10E3CE, kBullets = 0x10E3D6, kShots = 0x10E3DA, kHelpers = 0x10E3DE, kBombList = 0x10E3E2,
                       kAir = 0x10E3EA, kGround1 = 0x10E3F2, kGround2 = 0x10E3F6;
    // Where the ship's test goes on after the bullets and the enemies (it skips them for a ship with the 04 mark)
    constexpr uint32_t kShipTestDone = 0x00691A;

    // A word of the game's data: in its program (the first megabyte, or the bank seen at 200000) or in work RAM
    int DataWord(const Board &b, uint32_t at) {
        at &= 0xFFFFFE;
        if (at >= 0x100000 && at < 0x200000) {
            return SWord(b, at);
        }
        const size_t place = at < 0x100000 ? at : at < 0x300000 ? b.l.bankBase + (at & 0xFFFFF) : b.program.size();
        return place + 1 < b.program.size() ? static_cast<int16_t>(b.program[place] << 8 | b.program[place + 1]) : 0;
    }

    // The boss: the game keeps no mark of it, but its music (2C, the last one's 2E) begins as it comes, by the routine that
    // sends a sound (005D66). Kept with the board (Board::featureWords: saved with its states), cleared as a stage begins
    constexpr int kBossWord = 40;
    constexpr uint32_t kOrder = 0x10E522; // (the order of the stages' places: a long, words)

    uint32_t Player(int p) {
        return kPlayer1 + static_cast<uint32_t>(p) * kPlayerSpace;
    }
    bool Playing(const Board &b, int p) {
        const uint32_t ship = Long(b, Player(p));
        return ship >= 0x100000 && ship < 0x10F300 && SWord(b, Player(p) + kShips) >= 0;
    }
    bool InStage(const Board &b) {
        return Byte(b, kUserMode) == 2 && Word(b, kStagesBegun) < 20 && (Playing(b, 0) || Playing(b, 1)) && Byte(b, kStageWon) == 0;
    }
    int CurrentStage(const Board &b) {
        return InStage(b) ? static_cast<int>(Word(b, kStagesBegun)) : -1;
    }

    bool BeginStageHook(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        b.featureWords[kBossWord] = 0;
        const int want = shmup::TargetStage(b);
        // (as a game's first stage begins: the count and the place in the order are both counted on by the code here)
        if (want > 0 && want < 20 && Word(b, kStagesBegun) == 0xFFFF) {
            SetWord(b, kStagesBegun, static_cast<uint16_t>(want - 1));
            SetWord(b, kPlaceInOrder, static_cast<uint16_t>(want % 10 - 1));
        }
        return false;
    }
    bool ShipTestHook(M68K &c) {
        if (!shmup::Protected(static_cast<Board &>(c.bus))) {
            return false;
        }
        c.pc = kShipTestDone;
        return true;
    }
    bool ShipHitHook(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (shmup::Protected(b)) {
            const uint32_t marks = c.a[5] + 0x24;
            SetByte(b, marks, static_cast<uint8_t>(Byte(b, marks) & ~0x08));
        }
        return false;
    }

    bool SoundHook(M68K &c) {
        const uint8_t sound = static_cast<uint8_t>(c.d[0]);
        if (sound == 0x2C || sound == 0x2E) {
            static_cast<Board &>(c.bus).featureWords[kBossWord] = 1;
        }
        return false;
    }
    bool BossOn(const Board &b) {
        if (!InStage(b)) {
            return false;
        }
        // (the stages over the ocean and above the clouds, 3 and 7, have no boss: nothing to run ahead to)
        const int place = DataWord(b, Long(b, kOrder) + Word(b, kPlaceInOrder) * 2u);
        return b.featureWords[kBossWord] != 0 || place == 3 || place == 7;
    }

    int UnseenTo(Board &b, int /*stage*/, bool toBoss) {
        if (b.frame >= (toBoss ? 14000 : 3000)) {
            return -1;
        }
        if (InStage(b)) {
            return !toBoss || BossOn(b) ? -1 : 0;
        }
        if (b.frame < 360) {
            return 0;
        }
        if (Byte(b, kP1Active) == 0) {
            const uint64_t t = (b.frame - 360) % 40;
            return t < 4 ? kUnseenCoin : t >= 16 && t < 20 ? kUnseenStart : 0;
        }
        return (b.frame - 360) % 30 < 4 ? static_cast<int>(kInButton1) : 0;
    }

    void InfiniteShips(Board &b) {
        for (int p = 0; p < 2; p++) {
            if (Playing(b, p) && Word(b, Player(p) + kShips) < 2) {
                SetWord(b, Player(p) + kShips, 2);
            }
        }
    }
    void InfiniteBombs(Board &b) {
        for (int p = 0; p < 2; p++) {
            if (Playing(b, p) && Word(b, Player(p) + kBombs) < 2) {
                SetWord(b, Player(p) + kBombs, 2);
            }
        }
    }
    void MaxPower(Board &b) {
        for (int p = 0; p < 2; p++) {
            if (Playing(b, p)) {
                SetWord(b, Player(p) + kPower, 3);
                SetWord(b, Player(p) + kPowerTime, Word(b, Player(p) + kPowerFor));
            }
        }
    }

    // A list's boxes: each of an object's is a corner from its place and a size (up and across), of the bytes its
    // sprite gives (006926). `untested`: the marks an object is passed over for
    void ReadList(const Board &b, uint32_t list, HitBox::Kind kind, uint8_t untested, std::vector<HitBox> &out) {
        const uint32_t head = Long(b, list);
        if (head < 0x100000 || head >= 0x10F300 || Long(b, head + 0x0C) == 0) {
            return;
        }
        uint32_t at = Long(b, head);
        for (int n = 0; at >= 0x100000 && at < 0x10F300 && n < 64; n++, at = Long(b, at)) {
            if ((Byte(b, at + 0x0C) & 0x40) || (Byte(b, at + 0x24) & untested)) {
                continue;
            }
            const int count = Byte(b, at + 0x4B);
            const uint32_t boxes = Long(b, at + 0x46);
            const int up = SWord(b, at + 0x32), across = SWord(b, at + 0x34);
            for (int i = 0; i < count && i < 32; i++) {
                const uint32_t box = boxes + static_cast<uint32_t>(i) * 8;
                auto word = [&](uint32_t k) { return DataWord(b, box + k); };
                const float y1 = static_cast<float>(-(up + word(0)) - 16), x0 = static_cast<float>(across + word(2));
                const float y0 = y1 - static_cast<float>(word(4)), x1 = x0 + static_cast<float>(word(6));
                if (x1 > 0 && x0 < 320 && y1 > 0 && y0 < 224) {
                    out.push_back({x0, y0, x1, y1, kind, 2});
                }
            }
        }
    }
    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InStage(b)) {
            return;
        }
        ReadList(b, kGround1, HitBox::Ground, 0x05, out);
        ReadList(b, kGround2, HitBox::Ground, 0x05, out);
        ReadList(b, kAir, HitBox::Body, 0x05, out);
        ReadList(b, kShots, HitBox::Shot, 0x09, out);
        ReadList(b, kHelpers, HitBox::Shot, 0, out);
        ReadList(b, kBombList, HitBox::Shot, 0, out);
        ReadList(b, kBullets, HitBox::Bullet, 0x01, out);
        ReadList(b, kShipList, HitBox::Ship, 0, out);
    }

    shmup::Facts Facts() {
        shmup::Facts f;
        f.stages = {"Stage 1-1", "Stage 1-2", "Stage 1-3", "Stage 1-4", "Stage 1-5", "Stage 1-6", "Stage 1-7",
                    "Stage 1-8", "Stage 1-9", "Stage 1-10", "Stage 2-1", "Stage 2-2", "Stage 2-3", "Stage 2-4",
                    "Stage 2-5", "Stage 2-6", "Stage 2-7", "Stage 2-8", "Stage 2-9", "Stage 2-10"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(0x02DC0C, "begin stage", BeginStageHook);
                AddHook(0x0068FE, "ship tested", ShipTestHook);
                AddHook(0x024660, "ship hit", ShipHitHook);
                AddHook(0x005D66, "sound", SoundHook);
            }
        };
        f.stage = CurrentStage;
        f.inStage = InStage;
        f.bossOn = BossOn;
        f.unseenTo = UnseenTo;
        f.invincible = [](Board &, bool) {}; // (the hooks above ask shmup::Protected)
        f.infiniteShips = InfiniteShips;
        f.infiniteBombs = InfiniteBombs;
        f.maxPower = MaxPower;
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Bullet) | (1u << HitBox::Body) | (1u << HitBox::Shot) |
                     (1u << HitBox::Ground);
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = shmup::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0x20, 0x40, 0x0B, 0};
        g.soundtrack.noopCmd = 0x0F; // (no routine of its own in the sound program's table of the commands below 20)
        g.soundtrack.stopAllCmd = 0x0A;
        g.soundtrack.fadeOutCmd = 0x1F;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
