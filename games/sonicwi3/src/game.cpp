// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Aero Fighters 3 (Video System, 1995): facts for the shoot-'em-up toolkit (runtime/shmup.h).
//
// Its engine is Aero Fighters 2's (games/sonicwi2) with its fields moved. Each address here was found in this game's own
// 68000 code by the routine that uses it, and checked in its RAM as it plays:
//   10E872, 10E8C8  each player: the object of its ship (a long, 0 when there is none), +28 its ships in reserve (a word,
//                   FFFF: it is not playing), +3E its shot's power and +3D the most its ship's has (bytes), +2E the time
//                   left at the highest, set from +2C (02E784), +48 its bombs and +49 the most it can have (bytes)
//   10EA4F          the stage, 0 to 7, then 8 to 15 the second time round (FF before the first)
//   10EA50          the place it is in, 1 to 18 (the ways part after stages 1, 4 and 7: the table at 02E56A)
//   10EA5C          not 0: the stage set already, not counted on as it begins (02E510: a game continued)
//   10EA59          not 0 once a stage's boss is beaten: the ship leaves (028940)
//   10E83E..10E86E  the lists of objects (each a long: where the list's head is; +04 its last object, and in each object
//                   the one before it at +06; +0C 0: none), the hit tests 006048 and those before it go by them
//   an object:      +00 bit 6 not tested, +26 its marks (04 the ship cannot be hit, 05 an enemy that cannot, 08 hit),
//                   +34 its height (upwards), +36 its place across, +48 its boxes (a long), +4D how many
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

    constexpr uint32_t kPlayer1 = 0x10E872, kPlayerSpace = 0x56;
    constexpr uint32_t kShips = 0x28, kPower = 0x3E, kPowerMost = 0x3D, kPowerTime = 0x2E, kPowerFor = 0x2C, kBombs = 0x48;
    constexpr uint32_t kStage = 0x10EA4F, kPlace = 0x10EA50, kStageSet = 0x10EA5C, kStageWon = 0x10EA59;
    constexpr uint32_t kUserMode = 0x10FDAF; // (BIOS_USER_MODE: 2 a game, 1 its title and demo)
    constexpr uint32_t kP1Active = 0x10FDB6;
    // The lists' heads
    constexpr uint32_t kShipList = 0x10E83E, kBullets = 0x10E846, kShots = 0x10E84A, kHelpers = 0x10E84E, kBombList = 0x10E852,
                       kAir = 0x10E85A, kGround1 = 0x10E862, kGround2 = 0x10E866;
    // Where the ship's test goes on after the bullets and the enemies (it skips them for a ship with the 04 mark)
    constexpr uint32_t kShipTestDone = 0x0060AA;

    // A word of the game's data: in its program (the first megabyte, or the bank seen at 200000) or in work RAM
    int DataWord(const Board &b, uint32_t at) {
        at &= 0xFFFFFE;
        if (at >= 0x100000 && at < 0x200000) {
            return SWord(b, at);
        }
        const size_t place = at < 0x100000 ? at : at < 0x300000 ? b.l.bankBase + (at & 0xFFFFF) : b.program.size();
        return place + 1 < b.program.size() ? static_cast<int16_t>(b.program[place] << 8 | b.program[place + 1]) : 0;
    }

    // The boss: the game keeps no mark of it, but its music (34, the last ones 35 and 36) begins as it comes, by the routine that
    // sends a sound (00514E). Kept with the board (Board::featureWords: saved with its states), cleared as a stage begins
    constexpr int kBossWord = 40;
    // The places in the order of the game's own list of them (024D32, its stage select's: not reached in play), and the
    // stage each is at
    constexpr int kPlaces = 18;
    constexpr uint8_t kStageOf[kPlaces] = {0, 1, 1, 2, 2, 3, 3, 4, 4, 4, 5, 5, 5, 6, 6, 6, 7, 7};

    uint32_t Player(int p) {
        return kPlayer1 + static_cast<uint32_t>(p) * kPlayerSpace;
    }
    bool Playing(const Board &b, int p) {
        const uint32_t ship = Long(b, Player(p));
        return ship >= 0x100000 && ship < 0x10F300 && SWord(b, Player(p) + kShips) >= 0;
    }
    int Place(const Board &b) {
        const int place = Byte(b, kPlace), stage = Byte(b, kStage);
        return place >= 1 && place <= kPlaces && stage < 16 ? (stage >= 8 ? kPlaces : 0) + place - 1 : -1;
    }
    bool InStage(const Board &b) {
        return Byte(b, kUserMode) == 2 && Place(b) >= 0 && (Playing(b, 0) || Playing(b, 1)) && Byte(b, kStageWon) == 0;
    }
    int CurrentStage(const Board &b) {
        return InStage(b) ? Place(b) : -1;
    }

    bool BeginStageHook(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        b.featureWords[kBossWord] = 0;
        const int want = shmup::TargetStage(b);
        // (as a game's first stage begins: set as the game sets it for a game continued)
        if (want > 0 && want < 2 * kPlaces && Byte(b, kStage) == 0xFF) {
            SetByte(b, kStage, static_cast<uint8_t>(kStageOf[want % kPlaces] + (want >= kPlaces ? 8 : 0)));
            SetByte(b, kPlace, static_cast<uint8_t>(want % kPlaces + 1));
            SetByte(b, kStageSet, 1);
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
            const uint32_t marks = c.a[5] + 0x26;
            SetByte(b, marks, static_cast<uint8_t>(Byte(b, marks) & ~0x08));
        }
        return false;
    }

    bool SoundHook(M68K &c) {
        const uint8_t sound = static_cast<uint8_t>(c.d[0]);
        if (sound >= 0x34 && sound <= 0x36) {
            static_cast<Board &>(c.bus).featureWords[kBossWord] = 1;
        }
        return false;
    }
    bool BossOn(const Board &b) {
        if (!InStage(b)) {
            return false;
        }
        // (stages 3 and 6, the bonus ones, have no boss: nothing to run ahead to)
        const int stage = Byte(b, kStage) & 7;
        return b.featureWords[kBossWord] != 0 || stage == 2 || stage == 5;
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
            if (Playing(b, p) && Byte(b, Player(p) + kBombs) < 2) {
                SetByte(b, Player(p) + kBombs, 2);
            }
        }
    }
    void MaxPower(Board &b) {
        for (int p = 0; p < 2; p++) {
            if (Playing(b, p)) {
                SetByte(b, Player(p) + kPower, Byte(b, Player(p) + kPowerMost));
                SetWord(b, Player(p) + kPowerTime, Word(b, Player(p) + kPowerFor));
            }
        }
    }

    // A list's boxes: each of an object's is a corner from its place and a size (up and across), of the bytes its
    // sprite gives (0060B6). `untested`: the marks an object is passed over for
    void ReadList(const Board &b, uint32_t list, HitBox::Kind kind, uint8_t untested, std::vector<HitBox> &out) {
        const uint32_t head = Long(b, list);
        if (head < 0x100000 || head >= 0x10F300 || Long(b, head + 0x0C) == 0) {
            return;
        }
        uint32_t at = Long(b, head + 0x04); // (from its end, as the game goes: 00066A)
        for (int n = 0; at >= 0x100000 && at < 0x10F300 && n < 64; n++, at = Long(b, at + 0x06)) {
            if ((Byte(b, at) & 0x40) || (Byte(b, at + 0x26) & untested)) {
                continue;
            }
            const int count = Byte(b, at + 0x4D);
            const uint32_t boxes = Long(b, at + 0x48);
            const int up = SWord(b, at + 0x34), across = SWord(b, at + 0x36);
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
        // (named as the game's own list names them; the second time round, harder, has the same places)
        for (const char *round : {"", " (second round)"}) {
            for (const char *place : {"1: Tokyo", "2: Germany", "2: Africa", "3: Bonus, desert", "3: Bonus, sea", "4: Grand Canyon", "4: London",
                                      "5: London", "5: France", "5: Panama", "6: Bonus, sea", "6: Bonus, clouds", "6: Bonus, desert", "7: Africa", "7: Asia",
                                      "7: USSR", "8: Deep sea", "8: Moon"}) {
                f.stages.push_back(std::string("Stage ") + place + round);
            }
        }
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(0x02E510, "begin stage", BeginStageHook);
                AddHook(0x00608E, "ship tested", ShipTestHook);
                AddHook(0x02894A, "ship hit", ShipHitHook);
                AddHook(0x00514E, "sound", SoundHook);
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
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0x20, 0x3A, 0x0B, 0};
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
