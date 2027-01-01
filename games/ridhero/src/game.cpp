// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Riding Hero: its facts for the sports games' toolkit (runtime/sports.h), the first racing game here: a World Grand Prix
// that begins at any of its ten races, a clock that waits, and turbos that come back.
//
// Work RAM notes (68000 A5 = 0x1000C0; from the game's 68000 code, checked in RAM logs of scripted games):
//   0x1000E0 (u16) : what the game is doing: 8 a World Grand Prix race; 0x1000E2 (u16) : its step
//   0x1000F8 (u8)  : the race's clock, seconds in decimal digits; 0x1000F9 the 60ths left of one (0092F4)
//   0x100104 (u16) : the race, 0 the first (cleared at 00BA12, one more at 00D8B2)
//   0x100F78 (u16) : the turbos left (01301E); 0x100F74 (s16) : frames left of the one in use (012FF6)
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "ngcd.h"
#include "songs.h"

#include <string>

namespace neogecomp {

namespace {
    using sports::Byte;
    using sports::SetByte;
    using sports::SetWord;
    using sports::Word;

    constexpr uint32_t kDoing = 0x1000E0, kSeconds = 0x1000F8, kRace = 0x100104, kTurbos = 0x100F78, kTurboLeft = 0x100F74;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kIntroPc = 0x00C540; // a race's name comes up
    constexpr uint16_t kWorldGrandPrix = 8;
    constexpr int kRaces = 10;

    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    bool Playing(Board &b) {
        return Started(b) && Word(b, kDoing) == kWorldGrandPrix;
    }
    int Race(const Board &b) {
        return Started(b) && Word(b, kDoing) == kWorldGrandPrix ? Word(b, kRace) % kRaces : -1;
    }

    // Start at race: the World Grand Prix's first race becomes the one chosen, before its name comes up
    bool Intro(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kRaces && Started(b) && Word(b, kRace) == 0) {
            SetWord(b, kRace, static_cast<uint16_t>(want));
        }
        return false;
    }

    void InfiniteTime(Board &b) {
        if (Playing(b) && Byte(b, kSeconds) > 0 && Byte(b, kSeconds) < 0x30) {
            SetByte(b, kSeconds, 0x30);
        }
    }

    // (four, as a race begins with, once the one in use is over: its lamp is drawn from how many are left, 0130CC)
    void InfiniteTurbos(Board &b) {
        if (Playing(b) && Word(b, kTurbos) < 4 && sports::SWord(b, kTurboLeft) <= 0) {
            SetWord(b, kTurbos, 4);
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 1; i <= kRaces; i++) {
            f.stages.push_back("Race " + std::to_string(i));
        }
        f.stageLabel = "Start at race";
        f.stageHelp = "A new World Grand Prix starts at the race chosen and goes on from there (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kIntroPc, "race named", Intro);
            }
        };
        f.stage = Race;
        f.infiniteTime = InfiniteTime;
        f.aids = {{"infinite_turbos", "Infinite turbos", "The turbos of a World Grand Prix race never run out.", InfiniteTurbos}};
        f.playing = Playing;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0xE4E9, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
