// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Baseball Stars 2 (1992, SNK): facts for the arcade sports toolkit (runtime/sports.h).
//
// Work RAM notes (base a5 = 0x108000; found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x100021 (u8)          : how it is played: bit 7 = 1P against 2P (off: the pennant race, the computer the other side),
//                            bit 5 = the Exciting League (off: the Fighting League), bit 0 = the title's own show
//   0x1041D6 (BCD)         : the clock: hours or 0, minutes, seconds, then the frames of the second left (00A93E counts down)
//   0x1043E6, 0x1043E8 (u16) : each side's team: 0-5 the Exciting League's six, 6-11 the Fighting League's
//   0x1043F2, 0x1043F3 (BCD) : each side's runs (00B2EE)
//   0x104428 (u16)         : the inning, from 1; 0 until a game is set up
//   0x10442A (u8)          : 0 = the inning's top, 1 = its bottom; 0x10442B (u8) the outs (counted at 00C468, 00C9F2, 00CCE4)
//   The computer's first team is drawn at 001C5A (into the object's +0x50), and the wheel of teams stops there
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "ngcd.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using sports::Byte;
    using sports::SetByte;
    using sports::SetWord;
    using sports::Word;

    constexpr uint32_t kHow = 0x100021;
    constexpr uint8_t kTwoPlayers = 0x80, kExciting = 0x20;
    constexpr uint32_t kClock = 0x1041D6;
    constexpr uint32_t kTeams = 0x1043E6;
    constexpr uint32_t kRuns = 0x1043F2;
    constexpr uint32_t kInning = 0x104428, kOuts = 0x10442B;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr int kLeague = 6;

    // The computer's team has been drawn and the wheel is about to turn
    constexpr uint32_t kTeamDrawnPc = 0x001CC0;

    bool InMatch(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1) && Word(b, kInning) != 0 &&
               Word(b, kInning) < 100;
    }

    // (the whole game, the changes of side too: a match replay is one file a game)
    bool Playing(Board &b) {
        return InMatch(b);
    }

    int FromBcd(uint8_t v) {
        return (v >> 4) * 10 + (v & 15);
    }

    void Lives(const Board &b, int out[2]) {
        out[0] = FromBcd(Byte(b, kRuns));
        out[1] = FromBcd(Byte(b, kRuns + 1));
    }

    int Round(const Board &b) {
        return InMatch(b) ? 1 : 0;
    }

    // (the two teams: the pennant race goes on to the next one)
    int Match(const Board &b) {
        return InMatch(b) ? (Word(b, kTeams) << 8 | Word(b, kTeams + 2)) + 1 : 0;
    }

    // The other side to a person: the game is then one of 1P against 2P
    void GivenToPerson(Board &b, int side) {
        if ((side == 0 || side == 1) && InMatch(b)) {
            SetByte(b, kBiosPlayers + static_cast<uint32_t>(side), 1);
            SetByte(b, kHow, static_cast<uint8_t>(Byte(b, kHow) | kTwoPlayers));
        }
    }

    // The clock's frame never runs out, so neither does its second
    void InfiniteTime(Board &b) {
        if (InMatch(b) && (Byte(b, kClock) | Byte(b, kClock + 1) | Byte(b, kClock + 2)) != 0) {
            SetByte(b, kClock + 3, 0x3A);
        }
    }

    void NoOuts(Board &b) {
        if (InMatch(b) && Byte(b, kOuts) < 3) {
            SetByte(b, kOuts, 0);
        }
    }

    // Start against: the pennant race's first game is against the team chosen, of the league being played
    bool TeamDrawn(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want >= 0 && want < kLeague * 2 && (Byte(b, kHow) & kTwoPlayers) == 0) {
            const bool exciting = (Byte(b, kHow) & kExciting) != 0;
            const uint16_t team = static_cast<uint16_t>(want);
            if ((want < kLeague) == exciting && team != Word(b, kTeams)) {
                SetWord(b, c.a[4] + 0x50, team);
            }
        }
        return false;
    }

    int Opponent(const Board &b) {
        return InMatch(b) ? Word(b, kTeams + 2) : -1;
    }

    sports::Facts Facts() {
        sports::Facts f;
        f.stages = {"New York Monsters", "Tokyo Ninjas",   "Napoli Angels", "Taipei Hawks",   "Seoul Ivorys",      "Sydney Griffons",
                    "U.S.A. Bisons",     "Japan Samurais", "Italian Waves", "Taiwan Dragons", "Korean Red Vipers", "Aussie Thunders"};
        f.stageLabel = "Start against";
        f.stageHelp = "A new pennant race's first game is against the team chosen (Off: one the game draws). The first six are the "
                      "Exciting League's, the others the Fighting League's: one of the other league, or your own team, does nothing.";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kTeamDrawnPc, "the computer's team drawn", TeamDrawn);
            }
        };
        f.stage = Opponent;
        f.playing = Playing;
        f.lives = Lives;
        f.round = Round;
        f.match = Match;
        f.givenToPerson = GivenToPerson;
        f.infiniteTime = InfiniteTime;
        f.aids = {{"no_outs", "No outs", "Outs do not count, so the side at bat stays at bat.", NoOuts}};
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x43B6, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
