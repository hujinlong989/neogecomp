// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Ninja Combat (1990, Alpha Denshi): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (68000 A6 = 0x100000; found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x100632, 0x100682 (u8)  : the players' health; 0x1022F6, 0x1022F7 a quarter of what each has when full
//   0x101801 (u8)            : which section, 0-45 hex, ten a stage (the ones each stage begins at are listed at 00FC38)
//   0x101812 (u32)           : player 1's score, BCD
//   0x101818, 0x101828 (u16) : the players' time left, 64ths of a second, 2D00 when full
//   0x1022F0 (u8)            : 8 = a stage is played (FF while one is set up)
//   0x102400, 0x102401 (u8)  : which players play; the two bytes after them their lives, this one too, BCD
#include "../../../runtime/beat.h"
#include "../../../runtime/native68k.h"
#include "../../../runtime/screens.h"
#include "ngcd.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using beat::Byte;
    using beat::FromBcd;
    using beat::Long;
    using beat::SetByte;
    using beat::SetWord;
    using beat::Word;

    constexpr uint32_t kHealth[2] = {0x100632, 0x100682}, kFull = 0x1022F6, kSection = 0x101801, kScore = 0x101812;
    constexpr uint32_t kTime[2] = {0x101818, 0x101828}, kState = 0x1022F0, kPlays = 0x102400, kLives = 0x102402;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint64_t kBooted = 300;
    constexpr int kStages = 7, kSections = 10;
    constexpr uint16_t kTimeFull = 0x2D00;
    constexpr uint8_t kLivesFull = 3, kPlayed = 8;

    constexpr uint32_t kBeginPc = 0x00CC46; // a new game's first section is known (a memory card's, or 0)

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int CurrentStage(const Board &b) {
        const int stage = Byte(b, kSection) / kSections;
        return InGame(b) && Byte(b, kState) == kPlayed && stage < kStages ? stage : -1;
    }

    // The first stage of a new game: the one chosen
    bool Begin(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = beat::TargetStage(b);
        if (stage > 0 && stage < kStages && b.l.cartVectors && Byte(b, kSection) == 0) {
            SetByte(b, kSection, static_cast<uint8_t>(stage * kSections));
        }
        return false;
    }

    bool Plays(const Board &b, uint32_t side) {
        return CurrentStage(b) >= 0 && Byte(b, kPlays + side) != 0 && Byte(b, kHealth[side]) != 0;
    }
    void InfiniteHealth(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint8_t full = static_cast<uint8_t>(Byte(b, kFull + side) << 2);
            if (Plays(b, side) && Byte(b, kHealth[side]) < full) {
                SetByte(b, kHealth[side], full);
            }
        }
    }
    void InfiniteLives(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            if (Plays(b, side) && Byte(b, kLives + side) < kLivesFull) {
                SetByte(b, kLives + side, kLivesFull);
            }
        }
    }
    void InfiniteTime(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            if (Plays(b, side) && Word(b, kTime[side]) < kTimeFull) {
                SetWord(b, kTime[side], kTimeFull);
            }
        }
    }

    // Widescreen: the planes' columns past the board's edges, from their screens
    bool Scenery(Board &b) {
        b.video.beforeScene = [](void *board) { screens::Place(*static_cast<Board *>(board), 0x100000, 2, screens::Same::Blank, 16); };
        b.video.beforeSceneOf = &b;
        return true;
    }

    // A coin, Start, and A through the opening; score attack is player 1's from Start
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
        for (int i = 1; i <= kStages; i++) {
            f.stages.push_back("Stage " + std::to_string(i));
        }
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kBeginPc, "begin game", Begin);
            }
        };
        f.stage = CurrentStage;
        f.canStart = [](const Board &b) { return b.frame >= 320; };
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.infiniteHealth = InfiniteHealth;
        f.infiniteLives = InfiniteLives;
        f.infiniteTime = InfiniteTime;
        f.score = [](const Board &b) { return InGame(b) ? FromBcd(Long(b, kScore)) : 0; };
        f.scenery = Scenery;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = beat::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0x04, 0x1E, 0xFF, 0}; // (1E to 3F: effects)
        g.soundtrack.noopCmd = 0xFE;
        g.soundtrack.fadeOutCmd = 0xF8;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
