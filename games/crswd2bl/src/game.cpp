// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Crossed Swords II (1995, ADK): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (68000 A6 = 0x100000; found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x106208 (u8)            : the scene; the table at 0439B0 says which comes after each. 18, 1B, 1E, 21, 24, 27 hex are the
//                              maps before the story's six acts, 01 is the choice of a mode; 0x106209 (u8) : its step
//   0x103000, 0x103080       : the players: +72 (u16) health; +70 (u8) level, health when full by level at 015B94
//   0x106240, 0x1062A0 (u8)  : 1 = that player plays
#include "../../../runtime/beat.h"
#include "../../../runtime/native68k.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using beat::Byte;
    using beat::FromBcd;
    using beat::Long;
    using beat::SetByte;
    using beat::SetWord;
    using beat::Word;

    constexpr uint32_t kScene = 0x106208, kSceneStep = 0x106209;
    constexpr uint32_t kPlayers = 0x103000, kPlayerSize = 0x80, kHealth = 0x72, kLevel = 0x70, kFullTable = 0x015B94;
    constexpr uint32_t kPlays = 0x106240, kPlaysSize = 0x60;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint64_t kBooted = 300;
    constexpr int kActs = 6;
    constexpr uint8_t kMaps[kActs] = {0x18, 0x1B, 0x1E, 0x21, 0x24, 0x27};
    // Which act each scene from 0A on is part of, 1-6
    constexpr uint8_t kFirstScene = 0x0A;
    constexpr uint8_t kActOf[] = {
        1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6,           // 0A-15
        1, 2, 1, 2, 3, 2, 3, 4, 3, 4, 5, 4, 5, 6, 5, 6, 6, 6}; // 16-27

    constexpr uint32_t kStoryPc = 0x043A3E; // the story was chosen and its first map set (043A2A), or the choice goes on

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int CurrentStage(const Board &b) {
        const uint8_t scene = Byte(b, kScene);
        return InGame(b) && scene >= kFirstScene && scene < kFirstScene + sizeof kActOf ? kActOf[scene - kFirstScene] - 1 : -1;
    }

    // The story begins with the map before the act chosen
    bool Story(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int act = beat::TargetStage(b);
        if (InGame(b) && act >= 0 && act < kActs && Byte(b, kSceneStep) == 0 && Byte(b, kScene) == kMaps[0]) {
            SetByte(b, kScene, kMaps[act]);
        }
        return false;
    }

    void InfiniteHealth(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t player = kPlayers + side * kPlayerSize, table = kFullTable + 2u * (Byte(b, player + kLevel) & 0xF);
            const uint16_t full = static_cast<uint16_t>(b.program[table] << 8 | b.program[table + 1]);
            if (CurrentStage(b) >= 0 && Byte(b, kPlays + side * kPlaysSize) == 1 && Word(b, player + kHealth) != 0 && Word(b, player + kHealth) < full) {
                SetWord(b, player + kHealth, full);
            }
        }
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
        for (int i = 1; i <= kActs; i++) {
            f.stages.push_back("Act " + std::to_string(i));
        }
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kStoryPc, "story", Story);
            }
        };
        f.stage = CurrentStage;
        f.canStart = [](const Board &b) { return b.frame >= 320; };
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.infiniteHealth = InfiniteHealth;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = beat::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0x04, 0x24, 0xFF, 0}; // (24 to 3F: effects)
        g.soundtrack.effects = 1u << (0x15 - 0x04); // (one more)
        g.soundtrack.noopCmd = 0xFE;
        g.soundtrack.fadeOutCmd = 0xF8;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
