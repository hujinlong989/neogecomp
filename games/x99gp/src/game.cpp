// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// X-99 GP (2026, format_c): its facts for the sports games' toolkit (runtime/sports.h), as the other racing games': an Arcade
// game that begins at any of its three tracks, and energy that does not run out.
//
// Work RAM notes (from the game's 68000 code, version 0.1, checked in RAM logs of scripted games):
//   0x1026B6 (u16) : what the game is doing: 0 the title (a race behind it), 1 the countdown, 2 the race, 3 the finish, 4 the
//                    choice of ship, 5 of mode, 6 of track (the last two on a home console only)
//   0x1025B0 (u8)  : the mode: 0 Arcade (2nd or better goes on to the next track), 1 Single race, 2 Time attack
//   0x108B54 (u8)  : the track, 0 the first (0030F8 sets it up); 0x101A5A (u8) : the one the next race is to be on
//   0x1026C0 (s16) : the energy, 0x2508 when full (008A10); a boost takes 0x28 of it a frame (0097CA), a hit 0x578 (009120)
//   0x1026B8 (u16) : the place, 1 to 6; 0x101A4C (u16) : the laps done
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using sports::Byte;
    using sports::SetByte;
    using sports::SetWord;
    using sports::Word;

    constexpr uint32_t kDoing = 0x1026B6, kMode = 0x1025B0, kTrack = 0x108B54, kNextTrack = 0x101A5A, kEnergy = 0x1026C0;
    constexpr uint32_t kBiosMode = 0x10FDAF;
    // An Arcade game's first track has just been written (the first), its ship chosen: from the mode's page, and from a Start
    // at the title
    constexpr uint32_t kFromMenuPc = 0x003EEA, kFromTitlePc = 0x005A32;
    constexpr uint16_t kCountdown = 1, kFinish = 3, kEnergyFull = 0x2508;
    constexpr int kTracks = 3;

    // (the game says 2, a game played, to the BIOS at each Start, and 1 back at the title)
    bool Racing(const Board &b) {
        return b.l.cartVectors && Byte(b, kBiosMode) == 2 && Word(b, kDoing) >= kCountdown && Word(b, kDoing) <= kFinish;
    }
    bool Playing(Board &b) {
        return Racing(b);
    }
    int Track(const Board &b) {
        return Racing(b) && Byte(b, kTrack) < kTracks ? Byte(b, kTrack) : -1;
    }

    // Start at track: an Arcade game's first track becomes the one chosen
    bool FirstTrack(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kTracks && Byte(b, kMode) == 0) {
            SetByte(b, kNextTrack, static_cast<uint8_t>(want));
        }
        return false;
    }

    void InfiniteEnergy(Board &b) {
        if (Racing(b) && Word(b, kEnergy) != kEnergyFull) {
            SetWord(b, kEnergy, kEnergyFull);
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        f.stages = {"Track 1", "Track 2", "Track 3"};
        f.stageLabel = "Start at track";
        f.stageHelp = "A new Arcade game starts at the track chosen and goes on from there (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kFromMenuPc, "arcade game begun from the mode's page", FirstTrack);
                AddHook(kFromTitlePc, "arcade game begun from the title", FirstTrack);
            }
        };
        f.stage = Track;
        f.aids = {{"infinite_energy", "Infinite energy", "Boosts and hits take no energy.", InfiniteEnergy}};
        f.playing = Playing;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        // (its own sound program: 20 to 23 the music, 10 to 1F effects, 40 to 7F the engine; 03, a reset, is what stops the music)
        g.soundtrack.driver = Soundtrack::Driver::Range;
        g.soundtrack.musicFrom = 0x20;
        g.soundtrack.musicBelow = 0x24;
        g.soundtrack.stopCmd = 0x03;
        g.soundtrack.fadeCmd = 0;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
