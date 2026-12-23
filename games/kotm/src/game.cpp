// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// King of the Monsters (1991, SNK): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x100038 (u16)       : what the game does now (its routines' table is at 006C66): 4 is a match, from its city's screen
//                          to its result; 0x10003A (u16) the step of it (001372): 0 begins the match, 4 fights it
//   0x101FAE (u16)       : the match, 0 to 11: the six cities, twice
//   0x101FB4 (u32)       : the clock, in frames (007A10 counts it down); full: the board's own setting, 0x10FD84, which is
//                          minutes and seconds in BCD
//   0x101FBE (u16)       : who plays: 0 one player, 1 two together, 2 one against the other
//   0x101FF4 (u32)       : player 1's score, BCD
//   0x10202E, 0x10212E   : the two players' monsters: +0 (u8) which one, 0 none; +3C (u16) strength, 003C when full
//   0x1099E0 (16 bytes)  : who the opponents of these six matches are (005D26 fills it at the first match and the seventh)
#include "../../../runtime/beat.h"
#include "../../../runtime/native68k.h"
#include "../../../runtime/ring.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using beat::Byte;
    using beat::SetWord;
    using beat::Word;

    constexpr uint32_t kMode = 0x100038, kStep = 0x10003A, kMatch = 0x101FAE, kClock = 0x101FB4, kPlayers = 0x101FBE;
    constexpr uint32_t kScore = 0x101FF4;
    constexpr uint32_t kMonsters[2] = {0x10202E, 0x10212E}, kStrength = 0x3C;
    constexpr uint32_t kFirstMonster = 0x102020, kOpponents = 0x1099E0;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6, kTimeSetting = 0x10FD84;
    constexpr uint16_t kStrengthFull = 0x3C, kPlaysMatch = 4, kFights = 4, kVersus = 2;
    constexpr uint64_t kBooted = 300;
    constexpr int kMatches = 12, kRound = 6;

    constexpr uint32_t kBeginMatchPc = 0x00138E;  // step 0: the match whose number is at kMatch
    constexpr uint32_t kFirstOrder = 0x005D7A;    // the opponents of the first six, 16 bytes for each monster of player 1's
    constexpr uint32_t kSecondOrder = 0x005DEA;   // and of the last six

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int CurrentStage(const Board &b) {
        const uint16_t match = Word(b, kMatch);
        return InGame(b) && Word(b, kMode) == kPlaysMatch && Word(b, kPlayers) != kVersus && match < kMatches ? match : -1;
    }
    bool Fights(const Board &b) {
        return InGame(b) && Word(b, kMode) == kPlaysMatch && Word(b, kStep) == kFights;
    }

    // The first match of a new game: the chosen one (0 is only ever the first's number). The game fills in the opponents
    // at the first match and the seventh alone, so the ones between have them filled in here
    bool BeginMatch(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = beat::TargetStage(b);
        if (stage > 0 && stage < kMatches && CurrentStage(b) == 0) {
            const uint8_t mine = Byte(b, kMonsters[0]) != 0 ? Byte(b, kMonsters[0]) : Byte(b, kMonsters[1]);
            const uint32_t order = stage < kRound ? kFirstOrder + 16u * Byte(b, kFirstMonster) : kSecondOrder + 16u * mine;
            for (uint32_t i = 0; i < 16; i++) {
                beat::SetByte(b, kOpponents + i, b.program[order + i]);
            }
            SetWord(b, kMatch, static_cast<uint16_t>(stage));
        }
        return false;
    }

    void InfiniteHealth(Board &b) {
        for (const uint32_t monster : kMonsters) {
            const uint16_t strength = Word(b, monster + kStrength);
            if (Fights(b) && Byte(b, monster) != 0 && strength > 0 && strength < kStrengthFull) {
                SetWord(b, monster + kStrength, kStrengthFull);
            }
        }
    }

    void InfiniteTime(Board &b) {
        const uint32_t now = beat::Long(b, kClock);
        const uint32_t full = beat::FromBcd(Byte(b, kTimeSetting)) * 3600 + beat::FromBcd(Byte(b, kTimeSetting + 1)) * 60;
        if (Fights(b) && now > 0 && now < full) {
            SetWord(b, kClock, static_cast<uint16_t>(full >> 16));
            SetWord(b, kClock + 2, static_cast<uint16_t>(full));
        }
    }

    // Widescreen: the city is sprites 1-54, a column of tiles each, all there from the match's beginning
    void PlaceColumns(Board &b) {
        b.video.columns.clear();
        b.video.viewLeft = b.video.SettledView();
        ring::AddLoaded(b, 1, 54);
    }
    bool Scenery(Board &b) {
        b.video.beforeScene = [](void *board) { PlaceColumns(*static_cast<Board *>(board)); };
        b.video.beforeSceneOf = &b;
        return true;
    }

    // A coin, Start, and A through How to play and the choice of monster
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
        f.stages = {"Match 1", "Match 2", "Match 3", "Match 4", "Match 5", "Match 6",
                    "Match 7", "Match 8", "Match 9", "Match 10", "Match 11", "Match 12"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kBeginMatchPc, "begin match", BeginMatch);
            }
        };
        f.stage = CurrentStage;
        f.canStart = [](const Board &b) { return b.frame >= 320; };
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.infiniteHealth = InfiniteHealth;
        f.infiniteTime = InfiniteTime;
        f.score = [](const Board &b) { return InGame(b) ? beat::FromBcd(beat::Long(b, kScore)) : 0; };
        f.scenery = Scenery;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = beat::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0xD84A, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
