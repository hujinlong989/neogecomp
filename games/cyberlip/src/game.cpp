// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Cyber-Lip (1990, SNK): facts for the run-and-gun toolkit (runtime/runngun.h).
//
// Work RAM notes (found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x101001 (u8)        : the program's step, 4 = a game
//   0x101029 (u8)        : which section, 00-1C; the table at 00B290 names each (STAGE 1, STAGE 1 BOSS, MINUS STAGE)
//   0x101014, 0x101016   : where in the section the screen is
//   0x102080 + n * 0x100 : objects: players 1 and 2, 8 of their bombs (0x102280), 16 of their shots (0x102A80), and the others
//                          (0x104E80 on: 27, or 43 while 0x101052 is set). Before the address each is known by: -7C, -7A (u16) X and Y (upwards);
//                          -65 = in use; -56, -54 (u16) its box's middle from there, -52, -50 half its size; -45 = has been hit;
//                          -3E its kind; -3D (a player) cannot be hit; -38 on its way out; -37 0F = can touch. After it: +00 (u32)
//                          score, BCD; +1D lives, BCD; +65 which weapon; +6C-+74 (u16) what is left for each, BCD
//   0x107E25-0x107E27    : the clock: seconds and minutes, BCD, and the frames of this second
#include "../../../runtime/native68k.h"
#include "../../../runtime/ring.h"
#include "../../../runtime/runngun.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using runngun::Byte;
    using runngun::Long;
    using runngun::SetByte;
    using runngun::SetWord;
    using runngun::SWord;
    using runngun::Word;

    constexpr uint32_t kStep = 0x101001, kSection = 0x101029, kScreenX = 0x101014, kScreenY = 0x101016, kMore = 0x101052;
    constexpr uint32_t kPlayers = 0x102080, kThrown = 0x102280, kShots = 0x102A80, kOthers = 0x104E80, kObjectSize = 0x100;
    constexpr uint32_t kClockFrames = 0x107E27;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint64_t kBooted = 300;
    constexpr int kStages = 7, kSections = 0x1D, kWeapons = 5, kDown = 223, kLeft = 16; // (the screen's corner, Y counting upwards)
    constexpr uint8_t kStageAt[kStages] = {0x01, 0x04, 0x09, 0x0E, 0x13, 0x18, 0x1B}, kBossAt[kStages] = {0x02, 0x05, 0x0A, 0x0F, 0x14, 0x19, 0x1C};
    constexpr uint8_t kStageOf[kSections] = {1, 1, 1, 2, 2, 2, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 7, 7, 7};

    constexpr uint32_t kNextPc = 0x00B756;   // the next section is known
    constexpr uint32_t kHurtPc = 0x005EB0;   // a player about to be asked whether it was hit
    constexpr uint32_t kFirstPc = 0x0057F6, kAgainPc = 0x0059BE; // a player's first life, or its next, about to begin

    // The weapons' numbers in the game's order, where what is left of each is kept, and its most
    constexpr uint16_t kLeftAt[kWeapons + 1] = {0, 0x6C, 0x6E, 0x70, 0x72, 0x74}, kMost[kWeapons + 1] = {0, 0x400, 0x100, 0x200, 0x6, 0x20};

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 && Byte(b, kStep) == 4 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    uint32_t Player(const Board &b, uint32_t side) {
        const uint32_t player = kPlayers + side * kObjectSize;
        return InGame(b) && Byte(b, kSection) > 0 && Byte(b, player - 0x65) != 0 ? player : 0;
    }
    bool InStage(const Board &b) {
        return Byte(b, kSection) < kSections && (Player(b, 0) != 0 || Player(b, 1) != 0);
    }
    int CurrentStage(const Board &b) {
        return InStage(b) ? kStageOf[Byte(b, kSection)] - 1 : -1;
    }
    bool AtBoss(const Board &b, int) {
        return Byte(b, kSection) < kSections && Byte(b, kSection) >= kBossAt[kStageOf[Byte(b, kSection)] - 1];
    }

    // The section after the one played: a new game's first is the chosen stage's, and with Start in the stage at the boss each
    // stage begins at its boss's
    bool Next(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int chosen = runngun::TargetStage(b);
        if (!InGame(b)) {
            return false;
        }
        if (Byte(b, kSection) == kStageAt[0] && chosen > 0 && chosen < kStages) {
            SetByte(b, kSection, kStageAt[chosen]);
        }
        for (int stage = 0; stage < kStages && runngun::ChosenPoint(b) >= 0; stage++) {
            if (Byte(b, kSection) == kStageAt[stage]) {
                SetByte(b, kSection, kBossAt[stage]);
                break;
            }
        }
        return false;
    }
    bool Hurt(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (runngun::Protected(b)) {
            SetByte(b, c.a[0] - 0x45, 0);
        }
        return false;
    }
    bool Armed(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int weapon = runngun::StartWeapon(b) + 1;
        if (weapon >= 1 && weapon <= kWeapons) {
            SetByte(b, c.a[0] + 0x65, static_cast<uint8_t>(weapon));
            SetWord(b, c.a[0] + kLeftAt[weapon], kMost[weapon]);
        }
        return false;
    }

    void InfiniteLives(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t player = Player(b, side);
            if (player && Byte(b, player + 0x1D) < 2) {
                SetByte(b, player + 0x1D, 2);
            }
        }
    }
    void InfiniteAmmo(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t player = Player(b, side);
            for (int weapon = 1; player && weapon <= kWeapons; weapon++) {
                if (Word(b, player + kLeftAt[weapon]) != 0) {
                    SetWord(b, player + kLeftAt[weapon], kMost[weapon]);
                }
            }
        }
    }
    void InfiniteTime(Board &b) {
        if (InStage(b)) {
            SetByte(b, kClockFrames, 0);
        }
    }

    void AddBox(const Board &b, uint32_t object, HitBox::Kind kind, uint8_t owner, std::vector<HitBox> &out) {
        const int x = static_cast<int16_t>(SWord(b, object - 0x7C) + SWord(b, object - 0x56) - SWord(b, kScreenX) - kLeft);
        const int y = kDown - static_cast<int16_t>(SWord(b, object - 0x7A) + SWord(b, object - 0x54) - SWord(b, kScreenY));
        const int wide = SWord(b, object - 0x52), high = SWord(b, object - 0x50);
        if (wide <= 0 || high <= 0 || x + wide < 0 || x - wide > 320 || y + high < 0 || y - high > 224) {
            return;
        }
        HitBox made{static_cast<float>(x - wide), static_cast<float>(y - high), static_cast<float>(x + wide + 1), static_cast<float>(y + high + 1), kind, 2};
        made.owner = owner;
        out.push_back(made);
    }
    bool Live(const Board &b, uint32_t object) {
        return Byte(b, object - 0x65) != 0 && Byte(b, object - 0x38) == 0;
    }
    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InStage(b)) {
            return;
        }
        for (uint32_t n = 0; n < (Byte(b, kMore) ? 43u : 27u); n++) {
            const uint32_t object = kOthers + n * kObjectSize;
            if (!Live(b, object) || Byte(b, object - 0x37) != 0x0F) {
                continue;
            }
            const int kind = Byte(b, object - 0x3E) & 0xF;
            if ((kind == 1 || kind == 7) && Byte(b, object + 0x19) == 0 && Byte(b, object - 0x1A) == 0) {
                const bool safe = kind == 7 || Byte(b, object - 0x1F) != 0 || Byte(b, object - 0x1B) != 0;
                AddBox(b, object, safe ? HitBox::Bullet : HitBox::Body, 2, out);
            } else if (kind == 5 && Byte(b, object + 0x19) == 0) {
                AddBox(b, object, HitBox::Pickup, 2, out);
            }
        }
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t player = Player(b, side);
            if (player && Byte(b, player - 0x45) == 0 && (Byte(b, player - 0x3D) == 0 || runngun::Protected(b))) {
                AddBox(b, player, HitBox::Ship, static_cast<uint8_t>(side), out);
            }
        }
        for (uint32_t n = 0; n < 24; n++) {
            const uint32_t object = n < 8 ? kThrown + n * kObjectSize : kShots + (n - 8) * kObjectSize;
            if (Live(b, object) && Byte(b, object - 0x45) == 0) {
                AddBox(b, object, HitBox::Shot, Byte(b, object + 0x70) ? 1 : 0, out);
            }
        }
    }

    // Widescreen: the planes' columns past the board's edges, from the maps as 003B7E and 003CCE read them. Each has a block,
    // +2 (u16), +7 (u8) what of the map is loaded next, +8 (u8) into which of its sprites, and the sprites' places; the front
    // one is 22 sprites, two at a time, the back one 21. A stage that goes to the left has its map from right to left
    constexpr uint32_t kFront = 0x1010FC, kBack = 0x10113C, kFrontPlaces = 0x10117C, kBackPlaces = 0x1011D4;
    constexpr int kFrontFirst = 22, kFrontCount = 22, kBackFirst = 1, kBackCount = 21;
    constexpr uint32_t kFrontMap = 0x34900, kBlocks = 0x38EE0, kBackMap = 0x38660, kStrips = 0x3EEE0, kPalettes = 0x1F7C8;
    int PlaceOf(const Board &b, uint32_t places, int sprite) { // (from the board's left edge)
        return ((Word(b, places + static_cast<uint32_t>(sprite) * 4) + 96) & 511) - 96;
    }
    // Which of the map's columns sprite 0 would have, going on from `loaded` in sprite `at`, and the plane's columns
    template <typename Words> void AddPlane(Board &b, uint32_t places, int first, int count, int at, int loaded, int along, Words words) {
        const int moved = PlaceOf(b, places, at) - along * at * 16;
        const int seen = b.video.s.vram[0x8400 + first + at] >> 7, lag = ((seen - PlaceOf(b, places, at) + 256) & 511) - 256;
        ring::Add(b, first, moved + lag, 0, [&](int column, uint16_t *out) { return words(loaded + column * along - at, out); }, count, along);
    }
    int Along(const Board &b, uint32_t places, int before, int at) {
        return ((PlaceOf(b, places, at) - PlaceOf(b, places, before) + 256) & 511) < 256 ? -1 : 1;
    }
    void PlaceColumns(Board &b) {
        b.video.columns.clear();
        b.video.viewLeft = b.video.SettledView();
        const int front = (Byte(b, kFront + 8) + kFrontCount - 2) % kFrontCount;
        AddPlane(b, kFrontPlaces, kFrontFirst, kFrontCount, front, (Word(b, kFront + 2) - 1) * 2, Along(b, kFrontPlaces, front, front + 1),
                 [&](int column, uint16_t *words) {
                     if (column < 0) {
                         return false;
                     }
                     for (uint32_t row = 0; row < 16; row++) {
                         const uint32_t block = ring::RomWord(b, kFrontMap + static_cast<uint32_t>(column >> 1) * 16 + (row >> 1) * 2);
                         const uint16_t cell = ring::RomWord(b, kBlocks + (block * 8 & 0xFFFF) + static_cast<uint32_t>(column & 1) * 4 + (row & 1) * 2);
                         words[row * 2] = cell & 0x3FFF;
                         words[row * 2 + 1] = static_cast<uint16_t>(b.program[kPalettes + (cell & 0x3FFF)] << 8 | (cell >> 14 & 1) | (cell >> 12 & 8));
                     }
                     return true;
                 });
        const int back = Byte(b, kBack + 8) % kBackCount, before = (back + kBackCount - 1) % kBackCount;
        AddPlane(b, kBackPlaces, kBackFirst, kBackCount, back, Word(b, kBack + 2) * 16 + Byte(b, kBack + 7) - 1, Along(b, kBackPlaces, before, back),
                 [&](int column, uint16_t *words) {
                     if (column < 0) {
                         return false;
                     }
                     const uint16_t strip = ring::RomWord(b, kBackMap + static_cast<uint32_t>(column) * 2);
                     for (uint32_t row = 0; row < 16; row++) {
                         const uint16_t cell = ring::RomWord(b, kStrips + (strip & 0xFFFu) * 32 + row * 2);
                         words[row * 2] = cell & 0x7FFF;
                         words[row * 2 + 1] = static_cast<uint16_t>(b.program[kPalettes + (cell & 0x7FFF)] << 8 | (cell >> 12 & 8) | strip >> 15);
                     }
                     return true;
                 });
        ring::Sort(b);
    }
    bool Scenery(Board &b) {
        // (the shafts have walls as wide as the board's picture, and nothing past them)
        if (Word(b, kFrontPlaces + 2) != 0) {
            return false;
        }
        b.video.beforeScene = [](void *board) { PlaceColumns(*static_cast<Board *>(board)); };
        b.video.beforeSceneOf = &b;
        return true;
    }

    // A coin, and Start
    int UnseenTo(Board &b, int stage, bool) {
        if (b.frame >= 6000 || (stage < 0 ? InGame(b) : InStage(b))) {
            return -1;
        }
        if (b.frame < kBooted) {
            return 0;
        }
        const uint64_t t = (b.frame - kBooted) % 40;
        if (!InGame(b)) {
            return t < 4 ? kUnseenCoin : t >= 16 && t < 20 ? kUnseenStart : 0;
        }
        return t % 20 < 4 ? static_cast<int>(kInButton1) : 0;
    }

    runngun::Facts Facts() {
        runngun::Facts f;
        for (int i = 1; i <= kStages; i++) {
            f.stages.push_back("Stage " + std::to_string(i));
        }
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kNextPc, "next section", Next);
                AddHook(kHurtPc, "player hurt", Hurt);
                AddHook(kFirstPc, "first life", Armed);
                AddHook(kAgainPc, "next life", Armed);
            }
        };
        f.stage = CurrentStage;
        f.inStage = InStage;
        f.inGame = InGame;
        f.points = {"Boss"};
        f.atPoint = AtBoss;
        f.unseenTo = UnseenTo;
        f.invincible = [](Board &, bool) {}; // (Hurt, above, asks for itself)
        f.infiniteLives = InfiniteLives;
        f.infiniteTime = InfiniteTime;
        f.weapons = {"Auto", "Fire", "Wide", "Bazooka", "Grenade"};
        f.infiniteAmmo = InfiniteAmmo;
        f.score = [](const Board &b) { return InGame(b) ? runngun::FromBcd(Long(b, kPlayers)) : 0u; };
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Body) | (1u << HitBox::Bullet) | (1u << HitBox::Shot) | (1u << HitBox::Pickup);
        f.scenery = Scenery;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = runngun::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0xF5C1, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
