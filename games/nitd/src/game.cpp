// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Nightmare in the Dark (2000, Eleven / Gavaking): its facts for the action games' toolkit (runtime/runngun.h): a
// training mode that begins at any round, hit boxes, a score attack and the cheats.
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of scripted games):
//   0x100002, 03   : the clock: seconds left, frames of the next one; 60 seconds, 99 with a boss (0022CC)
//   0x10004A, 4B   : the stage, from 0 to 4, and its round, from 0 to 4, the last one the boss's (003520)
//   0x105C12 (u16) : the game's step: 6 = a round being played; 0x105C29 (u8) : nonzero in a game, 0 in the demo
//   0x10004E, 0x236 bytes a player : +0 (u8) 1 = comes in, 2 = playing, +7 (u8) lives, the one played among them, +0x0C
//                    (u32) its object, +0x10 (u32) the score, in decimal digits, +0x14, 16 where it is
//   An object, 0x66 bytes: +0x1E across, +0x22 down, and a player's: +0x4E (u16) nonzero while it dies, +0x50 (u16)
//                    frames for which nothing harms it (0060D8)
//   What harms a player is tested at 00601C: d5, d6 = where it is, d1, d2 = how near it must be, across and down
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

    constexpr uint32_t kSeconds = 0x100002, kStage = 0x10004A, kRound = 0x10004B, kStep = 0x105C12, kInGame = 0x105C29;
    constexpr uint32_t kPlayers = 0x10004E, kPlayerSize = 0x236;
    constexpr uint32_t kLives = 0x07, kObject = 0x0C, kScore = 0x10, kAcross = 0x14, kDown = 0x16;
    constexpr uint32_t kDying = 0x4E, kSafe = 0x50;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kSetUpPc = 0x0021CE;  // a round is about to be set up
    constexpr uint32_t kHarmPc = 0x00601C;   // does this harm a player?
    constexpr uint16_t kPlaying = 6;
    constexpr uint64_t kBooted = 300;
    constexpr int kRoundsAStage = 5, kStages = 25;
    constexpr int kTop = 16; // the picture's first line, in the game's own

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 && Byte(b, kInGame) != 0 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    bool InStage(const Board &b) {
        return InGame(b) && Word(b, kStep) == kPlaying;
    }
    int CurrentStage(const Board &b) {
        return InStage(b) ? Byte(b, kStage) * kRoundsAStage + Byte(b, kRound) : -1;
    }
    bool BossOn(const Board &b) {
        return InStage(b) && Byte(b, kRound) == kRoundsAStage - 1;
    }
    uint32_t Player(uint32_t side) {
        return kPlayers + side * kPlayerSize;
    }
    // A playing side's object, 0 when it has none
    uint32_t Object(const Board &b, uint32_t side) {
        const uint32_t at = Long(b, Player(side) + kObject) & 0xFFFFFF;
        const bool there = InStage(b) && Byte(b, Player(side)) == 2 && at >= 0x100000 && at < 0x10F000;
        return there && Word(b, at + kDying) == 0 ? at : 0;
    }

    // Start at stage
    bool SetUp(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = runngun::TargetStage(b);
        if (stage > 0 && stage < kStages && InGame(b) && Word(b, kStage) == 0) {
            SetByte(b, kStage, static_cast<uint8_t>(stage / kRoundsAStage));
            SetByte(b, kRound, static_cast<uint8_t>(stage % kRoundsAStage));
        }
        return false;
    }

    void Invincible(Board &b, bool on) {
        for (uint32_t side = 0; side < 2 && on; side++) {
            const uint32_t object = Object(b, side);
            if (object && Word(b, object + kSafe) < 2) {
                SetWord(b, object + kSafe, 2);
            }
        }
    }
    void InfiniteLives(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            if (InStage(b) && Byte(b, Player(side)) == 2 && Byte(b, Player(side) + kLives) < 3) {
                SetByte(b, Player(side) + kLives, 3);
            }
        }
    }
    void InfiniteTime(Board &b) {
        if (InStage(b) && Byte(b, kSeconds) != 0) {
            SetByte(b, kSeconds, BossOn(b) ? 99 : 60);
        }
    }

    // What the game tested against the players in the last frame that it did (for the picture only: nothing of the game's)
    struct Harm {
        int x, y, across, down;
    };
    std::array<Harm, 64> s_harms;
    size_t s_harmCount = 0;
    uint64_t s_harmFrame = 0;

    bool Tested(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (s_harmFrame != b.frame) {
            s_harmFrame = b.frame;
            s_harmCount = 0;
        }
        if (s_harmCount < s_harms.size()) {
            s_harms[s_harmCount++] = {static_cast<int16_t>(c.d[5]), static_cast<int16_t>(c.d[6]), static_cast<int16_t>(c.d[1]),
                                      static_cast<int16_t>(c.d[2])};
        }
        return false;
    }

    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InStage(b)) {
            return;
        }
        const auto add = [&](int x, int y, int across, int down, HitBox::Kind kind, int owner) {
            HitBox box{static_cast<float>(x - across), static_cast<float>(y - down - kTop), static_cast<float>(x + across + 1),
                       static_cast<float>(y + down + 1 - kTop), kind, 2};
            box.owner = static_cast<uint8_t>(owner);
            out.push_back(box);
        };
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t object = Object(b, side);
            if (object && (Word(b, object + kSafe) == 0 || runngun::Protected(b))) {
                add(static_cast<int16_t>(Word(b, Player(side) + kAcross)), static_cast<int16_t>(Word(b, Player(side) + kDown)), 1, 1,
                    HitBox::Ship, static_cast<int>(side));
            }
        }
        // (the reach is to the player's point: it is harmed when nearer than this, across and down)
        for (size_t n = 0; n < s_harmCount && s_harmFrame + 1 >= b.frame && s_harmFrame <= b.frame; n++) {
            const Harm &harm = s_harms[n];
            add(harm.x, harm.y, harm.across - 1, harm.down - 1, HitBox::Body, 2);
        }
    }

    // A coin, Start, and A through how to play and the story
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
        for (int i = 0; i < kStages; i++) {
            const int round = i % kRoundsAStage;
            f.stages.push_back("Stage " + std::to_string(1 + i / kRoundsAStage) +
                               (round == kRoundsAStage - 1 ? ", boss" : ", round " + std::to_string(1 + round)));
        }
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kSetUpPc, "round set up", SetUp);
                AddHook(kHarmPc, "harm tested", Tested);
            }
        };
        f.stage = CurrentStage;
        f.inStage = InStage;
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.invincible = Invincible;
        f.infiniteLives = InfiniteLives;
        f.infiniteTime = InfiniteTime;
        f.score = [](const Board &b) { return InGame(b) ? runngun::FromBcd(Long(b, Player(0) + kScore)) : 0u; };
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Body);
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = runngun::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x448F, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C | 1u << 0x1D | 1u << 0x1E;
        g.soundtrack.twoParamCmds = 1u << 0x14; // (a bank's command and its voice, both)
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
