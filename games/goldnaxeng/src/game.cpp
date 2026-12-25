// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Golden Axe Neo Geo (2025, h0ffman's port of Sega's game of 1989): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x103184 (u8)       : the stage, 0 to 4, and 5 for what comes after them
//   0x103060 (u8)       : bit 0 = the title or the demo, no player's game; bit 6 = the first stage's opening scene
//   0x103062, 0x103063 (u8) : the two players, bit 0 = in the game
//   0x102452, 0x1024D2 (u8) : ... their lives, this one too
//   0x1004AA, 0x1006AA (u8) : ... and their health, 0x30 when full (three bars of 0x10)
// The game counts no score while it is played (its last screen works one out), so there is no score attack.
#include "../../../runtime/beat.h"
#include "../../../runtime/native68k.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using beat::Byte;
    using beat::SetByte;

    constexpr uint32_t kStage = 0x103184, kDemo = 0x103060, kPlaying = 0x103062;
    constexpr uint32_t kLives[2] = {0x102452, 0x1024D2}, kHealth[2] = {0x1004AA, 0x1006AA};
    constexpr uint32_t kBiosMode = 0x10FDAF;
    constexpr uint8_t kHealthFull = 0x30;
    constexpr uint64_t kBooted = 300;
    constexpr int kStages = 5;

    constexpr uint32_t kStagePc = 0x002D74; // a stage about to be set up, the byte at kStage its number

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 && (Byte(b, kDemo) & 1) == 0 &&
               ((Byte(b, kPlaying) | Byte(b, kPlaying + 1)) & 1) != 0;
    }
    // (a player's health is only there once the stage has begun)
    int CurrentStage(const Board &b) {
        const int stage = Byte(b, kStage);
        return InGame(b) && stage < kStages && (Byte(b, kHealth[0]) != 0 || Byte(b, kHealth[1]) != 0) ? stage : -1;
    }

    // The first stage of a new game: the one chosen (0 is only ever the first's number)
    bool StageBegins(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = beat::TargetStage(b);
        if (stage > 0 && stage < kStages && InGame(b) && Byte(b, kStage) == 0) {
            SetByte(b, kStage, static_cast<uint8_t>(stage));
        }
        return false;
    }

    void InfiniteHealth(Board &b) {
        for (const uint32_t health : kHealth) {
            const uint8_t now = Byte(b, health);
            if (CurrentStage(b) >= 0 && now > 0 && now < kHealthFull) {
                SetByte(b, health, kHealthFull);
            }
        }
    }
    void InfiniteLives(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint8_t lives = Byte(b, kLives[side]);
            if (CurrentStage(b) >= 0 && (Byte(b, kPlaying + side) & 1) && lives > 0 && lives < 3) {
                SetByte(b, kLives[side], 3);
            }
        }
    }

    // A coin and Start past the credits and the title, and A through the choice of a player
    int UnseenTo(Board &b, int stage) {
        if (b.frame >= 6000 || (stage < 0 ? InGame(b) : CurrentStage(b) >= 0)) {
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

    beat::Facts Facts() {
        beat::Facts f;
        f.stages = {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kStagePc, "stage begins", StageBegins);
            }
        };
        f.stage = CurrentStage;
        f.canStart = [](const Board &b) { return b.frame >= 320; };
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.infiniteHealth = InfiniteHealth;
        f.infiniteLives = InfiniteLives;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = beat::MakeGame(Facts());
        // (its own sound program: C0 to CD the songs, 20 ends them, 26 to 40 their volume, 55 nothing)
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0xC0, 0xCE, 0x20};
        g.soundtrack.noopCmd = 0x55;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
