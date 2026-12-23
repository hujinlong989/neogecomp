// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Neo Turf Masters: its facts for the sports games' toolkit (runtime/sports.h): a round that begins at any of the course's 18
// holes, holes that never run out, and no wind.
//
// Work RAM notes (68000 A6 = 0x100000; from the game's 68000 code, checked in RAM logs of scripted rounds):
//   0x10D4BC (u16) : the hole, 1 to 18; a round sets it to 1 (00F48E, 059F26) and each hole played adds one (058660)
//   0x10D572 (u8)  : the holes player 1 may still play (3 for the first coin; one less as each ends, more for a birdie), 0x10D573
//                    player 2's; at none, "Continue?"
//   0x106FE0 (u16) : the wind, metres a second (made for each shot, 056E80 to 056FAE); 0x106FE2 (u16) where it blows, 0 to 15
//   0x107006 (u8)  : player 1's shot on this hole, from 1
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "songs.h"

#include <string>

namespace neogecomp {

namespace {
    using sports::Byte;
    using sports::SetByte;
    using sports::SetWord;
    using sports::Word;

    constexpr uint32_t kHole = 0x10D4BC, kHolesLeft = 0x10D572, kWind = 0x106FE0;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kRoundPc = 0x00F49E;  // a round is set up, at the course's first hole
    constexpr uint32_t kCoursePc = 0x059F2E; // and again as the course is loaded
    constexpr uint32_t kWindPc = 0x056FAE;  // the wind of the next shot is made
    constexpr int kHoles = 18;

    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int Hole(const Board &b) {
        const int hole = Word(b, kHole);
        return Started(b) && (Byte(b, kHolesLeft) || Byte(b, kHolesLeft + 1)) && hole >= 1 && hole <= kHoles ? hole - 1 : -1;
    }
    bool Playing(Board &b) {
        return Hole(b) >= 0;
    }

    enum { kKeepHoles, kNoWind };

    // Start at hole: the round's first hole becomes the one chosen
    bool RoundSetUp(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kHoles && Started(b) && Word(b, kHole) == 1) {
            SetWord(b, kHole, static_cast<uint16_t>(want + 1));
        }
        return false;
    }
    bool WindMade(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (sports::AidOn(b, kNoWind) && Started(b)) {
            SetWord(b, kWind, 0);
        }
        return false;
    }
    void KeepHoles(Board &b) {
        if (!Playing(b)) {
            return;
        }
        for (uint32_t side = 0; side < 2; side++) {
            const uint8_t left = Byte(b, kHolesLeft + side);
            if (Byte(b, kBiosPlayers + side) == 1 && left > 0 && left < 3) {
                SetByte(b, kHolesLeft + side, 3);
            }
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 1; i <= kHoles; i++) {
            f.stages.push_back("Hole " + std::to_string(i));
        }
        f.stageLabel = "Start at hole";
        f.stageHelp = "A new round starts at the hole chosen and goes on from there (Off: as the board, from the first).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kRoundPc, "round set up", RoundSetUp);
                AddHook(kCoursePc, "course loaded", RoundSetUp);
                AddHook(kWindPc, "wind made", WindMade);
            }
        };
        f.stage = Hole;
        f.playing = Playing;
        f.aids = {
            {"keep_holes", "Holes never run out", "The round goes on however the last hole went: no Continue screen", KeepHoles},
            {"no_wind", "No wind", "Every shot is made in still air", nullptr},
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::Nazca, 0x0084, 0, 0, 0x36, 0x06, 0};
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
