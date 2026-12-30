// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Top Player's Golf: its facts for the sports games' toolkit (runtime/sports.h): a round that begins at any of the course's 18
// holes, and holes that never run out.
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of scripted rounds):
//   0x100109 (u8)  : the hole on the course, from 0; 0x10019F (u8) the holes gone by in the round, the round over at 18 (00B3AE)
//   0x100200, 0x100280 : the players; +0x2C (u8) the holes they may still play (one a coin; none: "Continue")
//   0x100106 (u8)  : the shots taken on this hole
//   0x10006D (u8)  : the game: 0 stroke play, 1 match play, 2 Nassau
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "ngcd.h"
#include "songs.h"

#include <string>

namespace neogecomp {

namespace {
    using sports::Byte;
    using sports::SetByte;

    constexpr uint32_t kHole = 0x100109, kGone = 0x10019F, kPlayer = 0x100200, kPlayerSize = 0x80, kLeft = 0x2C;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kNextStrokePc = 0x00B3EE, kNextMatchPc = 0x00B44E; // stroke and match play: the next hole has been set
    constexpr int kHoles = 18;

    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    uint8_t Left(const Board &b, uint32_t side) {
        return Byte(b, kPlayer + side * kPlayerSize + kLeft);
    }
    int Hole(const Board &b) {
        const int hole = Byte(b, kHole);
        return Started(b) && (Left(b, 0) || Left(b, 1)) && hole < kHoles ? hole : -1;
    }
    bool Playing(Board &b) {
        return Hole(b) >= 0;
    }

    // Start at hole: the round's first hole becomes the one chosen, those before it gone by
    bool HoleSet(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kHoles && Started(b) && Byte(b, kGone) == 0 && Byte(b, kHole) == 0) {
            SetByte(b, kGone, static_cast<uint8_t>(want));
            SetByte(b, kHole, static_cast<uint8_t>(want));
        }
        return false;
    }
    void KeepHoles(Board &b) {
        for (uint32_t side = 0; Playing(b) && side < 2; side++) {
            if (Byte(b, kBiosPlayers + side) == 1 && Left(b, side) == 1) {
                SetByte(b, kPlayer + side * kPlayerSize + kLeft, 2);
            }
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 1; i <= kHoles; i++) {
            f.stages.push_back("Hole " + std::to_string(i));
        }
        f.stageLabel = "Start at hole";
        f.stageHelp = "A new stroke play or match play round starts at the hole chosen and goes on from there (Off: as the board, from the "
                      "first).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kNextStrokePc, "next hole set", HoleSet);
                AddHook(kNextMatchPc, "next hole set (match play)", HoleSet);
            }
        };
        f.stage = Hole;
        f.playing = Playing;
        f.aids = {{"keep_holes", "Holes never run out", "The round goes on however the last hole went: no Continue screen", KeepHoles}};
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0xC848, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
