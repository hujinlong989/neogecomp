// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Legend of Success Joe (1991, Wave): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of a scripted game):
//   0x100300, 0x100700       : player 1's and player 2's blocks (two players take turns, a chapter each)
//     +04 (u16)              : the chapter, 0-9, in its low digit (the odd ones in the ring); FFFF nobody; 8000 added after a loss
//     +62, +64 (u16)         : life and life as drawn, 78 hex when full
//     +82, +86 (u32)         : score and score as drawn, in hundreds
//   0x10FDAF (u8)            : the BIOS's mode, 2 while a game is under way
#include "../../../runtime/beat.h"
#include "../../../runtime/native68k.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using beat::Byte;
    using beat::Long;
    using beat::SetWord;
    using beat::Word;

    constexpr uint32_t kPlayers = 0x100300, kPlayerSize = 0x400, kChapter = 0x04, kLife = 0x62, kLifeDrawn = 0x64, kScore = 0x82;
    constexpr uint32_t kFlags = 0x100000, kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint64_t kBooted = 300;
    constexpr int kChapters = 10;
    constexpr uint16_t kNobody = 0xFFFF, kLifeFull = 0x78;

    constexpr uint32_t kChapterPc = 0x000BFE; // a chapter begins, the player's block in A5

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    // (whose turn it is, as 00183E has it)
    uint32_t Player(const Board &b) {
        return kPlayers + (Byte(b, kFlags + 1) & 0x20 ? kPlayerSize : 0);
    }
    int CurrentStage(const Board &b) {
        const uint16_t chapter = Word(b, Player(b) + kChapter);
        return InGame(b) && chapter != kNobody && (chapter & 0xF) < kChapters ? chapter & 0xF : -1;
    }

    bool ChapterBegins(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int chapter = beat::TargetStage(b);
        if (InGame(b) && chapter > 0 && chapter < kChapters && Word(b, c.a[5] + kChapter) == 0 && Long(b, c.a[5] + kScore) == 0) {
            SetWord(b, c.a[5] + kChapter, static_cast<uint16_t>(chapter));
        }
        return false;
    }

    void InfiniteHealth(Board &b) {
        const uint32_t player = Player(b);
        if (CurrentStage(b) >= 0 && Word(b, player + kLife) != 0 && Word(b, player + kLife) < kLifeFull) {
            SetWord(b, player + kLife, kLifeFull);
            SetWord(b, player + kLifeDrawn, kLifeFull);
        }
    }

    // A coin, Start, and A through the opening; score attack is player 1's from Start
    int UnseenTo(Board &b, int stage) {
        if (b.frame >= 6000 || (stage < 0 ? InGame(b) : CurrentStage(b) == stage)) {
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
        for (int i = 1; i <= kChapters; i++) {
            f.stages.push_back("Chapter " + std::to_string(i));
        }
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kChapterPc, "chapter begins", ChapterBegins);
            }
        };
        f.stage = CurrentStage;
        f.canStart = [](const Board &b) { return b.frame >= 320; };
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.infiniteHealth = InfiniteHealth;
        f.score = [](const Board &b) { return Long(b, kPlayers + kScore) * 100; };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = beat::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0xBE2E, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
