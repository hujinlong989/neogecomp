// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Neo Drift Out: New Technology: its facts for the sports games' toolkit (runtime/sports.h): a rally that begins at any stage,
// the practice left out, and a clock that waits.
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of scripted rallies):
//   0x101202 (u16) : the stage: 0 the practice, 1 to 6 the rally's; a new rally clears it (00B2A8), each stage adds one (00B3B2)
//   0x103334 (s32) : the clock, frames and 65536ths of one (016A82); below nought it is red, and at -1200 the rally is over
//   0x10333C (s32) : the rally's whole time, the same way
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "ngcd.h"
#include "songs.h"

#include <string>

namespace neogecomp {

namespace {
    using sports::Byte;
    using sports::SetWord;
    using sports::SWord;
    using sports::Word;

    constexpr uint32_t kStage = 0x101202, kClock = 0x103334;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kRallyPc = 0x00B2B0; // a new rally's stage has been set
    constexpr int kStages = 6;

    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    bool Playing(Board &b) {
        return Started(b) && SWord(b, kClock) > -1200 && SWord(b, kClock) != 0;
    }
    int Stage(const Board &b) {
        const int stage = Word(b, kStage);
        return Started(b) && stage >= 1 && stage <= kStages ? stage - 1 : -1;
    }

    // Start at stage: the rally's first stage becomes the one chosen
    bool RallySetUp(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want >= 0 && want < kStages && Started(b) && Word(b, kStage) == 0) {
            SetWord(b, kStage, static_cast<uint16_t>(want + 1));
        }
        return false;
    }

    // (the clock is not let below ten seconds; it starts higher)
    void InfiniteTime(Board &b) {
        if (Playing(b) && SWord(b, kClock) < 600) {
            SetWord(b, kClock, 600);
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 1; i <= kStages; i++) {
            f.stages.push_back("Stage " + std::to_string(i));
        }
        f.stageLabel = "Start at stage";
        f.stageHelp = "A new rally starts at the stage chosen, without the practice, and goes on from there (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kRallyPc, "rally set up", RallySetUp);
            }
        };
        f.stage = Stage;
        f.infiniteTime = InfiniteTime;
        f.playing = Playing;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x4AB7, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
