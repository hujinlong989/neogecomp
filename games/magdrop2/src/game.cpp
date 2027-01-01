// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Magical Drop II (1996, Data East): the facts of its matches, 1P against the computer (VS CPU) or 2P, for the 1v1 games'
// toolkit (runtime/sports.h): match replays, taking over a side and online sets. Puzzle mode is played alone and is no match.
//
// Work RAM notes (found from RAM logs of scripted matches, checked in the game's 68000 code):
//   0x1000BE (u8)   : the round's result: 0 while it is played; bits 0 / 1 = 1P / 2P lost, 5 / 6 = the match is 1P's / 2P's
//                     (set from 0x003554 on; cleared at 0x002E18 as the next round is set up)
//   0x1000BF bit 3  : a match is over and the next one not set up yet (tested at 0x002CBE)
//   0x100070 (u8)   : the mode (0 = VS CPU, 2 = Puzzle, 3 = the attract show)
//   0x100072 (u8)   : VS CPU's match (0 = the first), which is also the opponent's number (0x005098)
//   0x100074 (u16)  : the rounds that win the match (0x0035D6)
//   0x100076, 78    : the quota a match against the computer / of two players starts with (0x0050CA)
//   0x100114 (u8)   : who plays: 1 = 1P, 2 = 2P, 3 = both
//   0x100117, 118   : each side's character; FF = the computer's
//   0x10011A, 11B   : rounds 1P / 2P won (0x0035CA)
//   0x100800, 0x100900 : each side's clown; bit 5 of its first byte = a person plays it
//   0x100A04, 0x100A24 (u16) : frames to each side's next line (0054E2)
//   0x100A40, 0x100A60 : each side's board; its first byte's bit 7 = in use
//     +0x0A (u16) its quota left, +0x0E (u16) frames until lines come faster (0x005378)
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "ngcd.h"
#include "songs.h"

namespace neogecomp {

using sports::Byte;
using sports::SetByte;
using sports::Word;

namespace {
    constexpr uint32_t kResult = 0x1000BE, kOver = 0x1000BF, kMode = 0x100070, kMatch = 0x100072;
    constexpr uint32_t kQuota = 0x100076, kQuotaTwo = 0x100078, kPlayers = 0x100114, kWins = 0x10011A;
    constexpr uint32_t kClown = 0x100800, kClownSize = 0x100, kSide = 0x100A40, kSideSize = 0x20;
    constexpr uint32_t kQuotaLeft = 0x0A, kLines = 0x100A00;
    constexpr uint32_t kSetUpPc = 0x0029DA; // the characters are chosen, the first match comes
    constexpr uint32_t kBiosMode = 0x10FDAF;
    constexpr uint8_t kPerson = 0x20;
    constexpr int kMatches = 10;

    bool Person(const Board &b, uint32_t side) {
        return (Byte(b, kClown + side * kClownSize) & kPerson) != 0;
    }

    // (a side's clown is out in a match, and stays where it was once the game is over; 1000BF bit 7 is up while the drops
    // are in play)
    bool InMatch(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 && Byte(b, kMode) == 0 &&
               (Byte(b, kClown) & Byte(b, kClown + kClownSize) & 0x80u) != 0 && (Person(b, 0) || Person(b, 1));
    }

    bool Playing(Board &b) {
        return InMatch(b) && Byte(b, kResult) == 0 && (Byte(b, kOver) & 0x88u) == 0x80u;
    }

    // (the rounds won, then the quota: the side with less of it left is ahead)
    void Lives(const Board &b, int out[2]) {
        for (uint32_t side = 0; side < 2; side++) {
            out[side] = Byte(b, kWins + side) * 1000 + 999 - static_cast<int>(Word(b, kSide + side * kSideSize + kQuotaLeft));
        }
    }

    int Round(const Board &b) {
        return InMatch(b) ? 1 + Byte(b, kWins) + Byte(b, kWins + 1) : 0;
    }

    int Match(const Board &b) {
        return InMatch(b) ? 1 + Byte(b, kMatch) : 0;
    }

    void GivenToPerson(Board &b, int side) {
        if ((side == 0 || side == 1) && InMatch(b)) {
            const uint32_t clown = kClown + static_cast<uint32_t>(side) * kClownSize;
            SetByte(b, clown, Byte(b, clown) | kPerson);
        }
    }

    // Start at opponent: a VS CPU game's first match becomes the one chosen, and the game goes on from there
    bool SetUp(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kMatches && Byte(b, kMode) == 0 && Byte(b, kMatch) == 0 && Byte(b, kPlayers) != 3) {
            SetByte(b, kMatch, static_cast<uint8_t>(want));
        }
        return false;
    }

    // Endless quota: both sides' stay where the match starts them, so that no number of drops ends it
    void EndlessQuota(Board &b) {
        if (!Playing(b)) {
            return;
        }
        const uint16_t quota = Word(b, Byte(b, kPlayers) == 3 ? kQuotaTwo : kQuota);
        for (uint32_t side = 0; side < 2; side++) {
            sports::SetWord(b, kSide + side * kSideSize + kQuotaLeft, quota);
        }
    }

    // Lines wait: no line drops by itself on a person's side. The other side's attacks still drop them
    void LinesWait(Board &b) {
        for (uint32_t side = 0; side < 2 && Playing(b); side++) {
            const uint32_t timer = kLines + side * kSideSize + 4;
            if (Person(b, side) && Word(b, timer) < 0x40) {
                sports::SetWord(b, timer, 0x40);
            }
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 1; i <= kMatches; i++) {
            f.stages.push_back("Opponent " + std::to_string(i));
        }
        f.stageLabel = "Start at opponent";
        f.stageHelp = "A new VS CPU game starts against the opponent chosen and goes on from there (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kSetUpPc, "characters chosen", SetUp);
            }
        };
        f.aids = {{"endless_quota", "Endless quota",
                   "Both sides' quotas stay full in a match, so it goes on until somebody's drops reach the bottom.", EndlessQuota},
                  {"lines_wait", "Lines wait",
                   "No line drops by itself on your side of a match. The other side's attacks still drop them.", LinesWait}};
        f.playing = Playing;
        f.lives = Lives;
        f.round = Round;
        f.match = Match;
        f.givenToPerson = GivenToPerson;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        // Data East's driver, as Windjammers has it: 16 and the song's number, 15 stops it
        g.soundtrack = {Soundtrack::Driver::DataEast, 0x7100, 0, 0, 0, 0x15, 0};
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
