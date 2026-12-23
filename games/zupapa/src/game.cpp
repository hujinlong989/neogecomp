// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Zupapa!: its facts for the action games' toolkit (runtime/runngun.h): a training mode that begins at any world, hit
// boxes, a score attack and the cheats.
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of scripted games):
//   0x101898 (u16) : the world, counted in the order they are played: 0 before the first, 9 for the ending (033A60)
//   0x101878 (u16) : its place on the map, and 0x101884 (u8 each) : FF for the places that are done (0355AA)
//   0x101C08 (u16) : 1 in a world, 0 on the map; 0x10000A (u16) : 1 while the game runs
//   0x101858 (u16) : the clock, a frame each: at 258 the hurry, at 1 what comes for the player (005480); 07D0 is what the
//                    game itself gives after a life lost (005BD4)
//   0x1002C0, C2 (u16) : the lives, the one played among them; 0x102000, 04 : the scores (u32, in decimal digits)
//   0x10024A, 4C (u16) : what each player does: bit 0 = dying
//   0x1081DC, E4 / 0x1084DC, E4 (u16) : where each player is, up from the top (negative) and across, 16 to a pixel
//   0x10A2DC, E4 (u16) : frames for which nothing harms it (00535A, 0048BE)
//   What an enemy touches is looked for at 02319E, its box at 0x100200..06 (across from, up from, across to, up to); d1 =
//   the kind looked for, 0100 a player, d2 = the first object looked at. Some only look ahead for the player so; what is
//   found is harmed only for 01277C (every 4th frame) and 0127C6 (every other), the callers known by where they return to
#include "../../../runtime/native68k.h"
#include "../../../runtime/runngun.h"
#include "songs.h"

#include <array>
#include <string>

namespace neogecomp {

namespace {
    using runngun::Byte;
    using runngun::Long;
    using runngun::SetByte;
    using runngun::SetWord;
    using runngun::Word;

    constexpr uint32_t kWorld = 0x101898, kPlace = 0x101878, kDone = 0x101884, kInWorld = 0x101C08, kRuns = 0x10000A;
    constexpr uint32_t kClock = 0x101858, kLives = 0x1002C0, kScore = 0x102000;
    constexpr uint32_t kDoing[] = {0x10024A, 0x10024C}, kUp[] = {0x1081DC, 0x1081E4}, kAcross[] = {0x1084DC, 0x1084E4};
    constexpr uint32_t kSafe[] = {0x10A2DC, 0x10A2E4};
    constexpr uint32_t kLooked = 0x100200;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kMapPc = 0x0339B0;    // the map is about to open
    constexpr uint32_t kTouchedPc = 0x02319E; // which object does this one touch?
    constexpr uint32_t kHarmsPc = 0x0127A0, kHarmsAlsoPc = 0x0127F4; // where the tests that harm return to
    constexpr uint16_t kAPlayer = 0x0100, kPlayerObjects = 0x6E;
    constexpr uint16_t kHurry = 0x04B0, kFresh = 0x07D0;
    constexpr uint64_t kBooted = 300;
    constexpr int kWorlds = 8;
    constexpr int kTop = 16; // the picture's first line, in the game's own

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    bool InStage(const Board &b) {
        return InGame(b) && Word(b, kRuns) == 1 && Word(b, kInWorld) == 1 && Word(b, kWorld) >= 1 && Word(b, kWorld) <= kWorlds;
    }
    int CurrentStage(const Board &b) {
        return InStage(b) ? Word(b, kWorld) - 1 : -1;
    }
    bool Alive(const Board &b, uint32_t side) {
        return InStage(b) && Byte(b, kBiosPlayers + side) == 1 && (Word(b, kDoing[side]) & 0x100u) == 0;
    }

    // Start at world: the map opens as it does after the worlds before the one chosen, their places done
    bool MapOpens(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int world = runngun::TargetStage(b);
        if (world > 0 && world < kWorlds && InGame(b) && Word(b, kWorld) == 0) {
            SetWord(b, kWorld, static_cast<uint16_t>(world));
            SetWord(b, kPlace, static_cast<uint16_t>(world - 1));
            for (uint32_t place = 0; place < static_cast<uint32_t>(world); place++) {
                SetByte(b, kDone + place, 0xFF);
            }
        }
        return false;
    }

    void Invincible(Board &b, bool on) {
        for (uint32_t side = 0; side < 2 && on; side++) {
            if (Alive(b, side) && Word(b, kSafe[side]) < 2) {
                SetWord(b, kSafe[side], 2);
            }
        }
    }
    void InfiniteLives(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t lives = kLives + side * 2;
            if (InStage(b) && Byte(b, kBiosPlayers + side) == 1 && Word(b, lives) != 0 && Word(b, lives) < 3) {
                SetWord(b, lives, 3);
            }
        }
    }
    void InfiniteTime(Board &b) {
        if (InStage(b) && Word(b, kClock) != 0 && Word(b, kClock) < kHurry) {
            SetWord(b, kClock, kFresh);
        }
    }

    // The boxes that would harm a player, each as it was last tested (for the picture only: nothing of the game's)
    struct Box {
        int left, top, right, bottom;
    };
    struct Look {
        uint32_t object;
        uint64_t frame;
        Box box;
    };
    std::array<Look, 64> s_looks{};
    constexpr uint64_t kLookLasts = 5;

    // (the game's own places, 16 to a pixel, up from the top negative)
    Box OnScreen(uint16_t across, uint16_t up, uint16_t acrossTo, uint16_t upTo) {
        const auto pixels = [](uint16_t v) { return static_cast<int>(static_cast<int16_t>(v)) / 16; };
        return {pixels(across), -pixels(up) - kTop, pixels(acrossTo), -pixels(upTo) - kTop};
    }

    bool Touched(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const uint32_t back = Long(b, c.a[7] & 0xFFFFFF);
        if ((back != kHarmsPc && back != kHarmsAlsoPc) || (c.d[1] & 0xFFFF) != kAPlayer || (c.d[2] & 0xFFFF) != kPlayerObjects) {
            return false;
        }
        const uint32_t object = c.a[6] & 0xFFFFFF;
        Look *place = &s_looks[0];
        for (Look &look : s_looks) {
            if (look.object == object) {
                place = &look;
                break;
            }
            if (look.frame < place->frame) {
                place = &look;
            }
        }
        *place = {object, b.frame,
                  OnScreen(Word(b, kLooked), Word(b, kLooked + 2), Word(b, kLooked + 4), Word(b, kLooked + 6))};
        return false;
    }

    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InStage(b)) {
            return;
        }
        const auto add = [&](const Box &from, HitBox::Kind kind, int owner) {
            HitBox box{static_cast<float>(from.left), static_cast<float>(from.top), static_cast<float>(from.right),
                       static_cast<float>(from.bottom), kind, 2};
            box.owner = static_cast<uint8_t>(owner);
            out.push_back(box);
        };
        for (uint32_t side = 0; side < 2; side++) {
            if (Alive(b, side) && (Word(b, kSafe[side]) == 0 || runngun::Protected(b))) {
                // (its box from its place: 0231EA)
                const uint16_t across = static_cast<uint16_t>(Word(b, kAcross[side]) + 0x80);
                const uint16_t up = static_cast<uint16_t>(Word(b, kUp[side]) - 0x100);
                add(OnScreen(across, up, static_cast<uint16_t>(across + 0x100), static_cast<uint16_t>(up - 0x100)), HitBox::Ship,
                    static_cast<int>(side));
            }
        }
        for (const Look &look : s_looks) {
            if (look.object != 0 && look.frame <= b.frame && look.frame + kLookLasts > b.frame) {
                add(look.box, HitBox::Body, 2);
            }
        }
    }

    // A coin, Start, and A through how to play and the map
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
        for (int i = 1; i <= kWorlds; i++) {
            f.stages.push_back("World " + std::to_string(i));
        }
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kMapPc, "map opens", MapOpens);
                AddHook(kTouchedPc, "touch looked for", Touched);
            }
        };
        f.stage = CurrentStage;
        f.inStage = InStage;
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.invincible = Invincible;
        f.infiniteLives = InfiniteLives;
        f.infiniteTime = InfiniteTime;
        f.score = [](const Board &b) { return InGame(b) ? runngun::FromBcd(Long(b, kScore)) : 0u; };
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Body);
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = runngun::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x627F, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
