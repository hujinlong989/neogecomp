// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Idol Mahjong Final Romance 2 (1995, Video System): its facts for the board and mahjong games' tools (runtime/sports.h):
// the opponent to start against, the points, the opponent's points and a turn's clock.
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of scripted games):
//   0x100E6A (u32)           : a turn's clock, in frames from 258 hex (0148CA, 014A2E, 015406; it goes down at 0142CA)
//   0x101380, 0x101384 (u32) : which opponent, 0-8, and the matches won against them (a new game: 01BDCA)
//   0x101388 (u32)           : how hard the opponent is, 0-15, one more for each (01C158)
//   0x10216E, 0x1021C4 (u16) : the player's and the opponent's points, in hundreds, signed (0 and below: lost, 01C002)
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "ngcd.h"
#include "songs.h"

namespace neogecomp {

using sports::Byte;
using sports::Long;
using sports::SetWord;
using sports::Word;

namespace {
    constexpr uint32_t kTurnClock = 0x100E6A, kOpponent = 0x101380, kSkill = 0x101388, kMine = 0x10216E, kTheirs = 0x1021C4;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kNewGamePc = 0x01BDF0; // a new game's words are ready
    constexpr uint32_t kCallPc = 0x0148F2;    // a turn goes on: what to do with the tile drawn
    constexpr uint32_t kThrowPc = 0x014A56;   // which tile to throw
    constexpr uint32_t kChoicePc = 0x015428;  // which tiles to call with
    constexpr uint32_t kTrackPc = 0x0003CE;   // d0: what to do with which of the CD's tracks. On the cartridge it does nothing
    constexpr int kOpponents = 9;
    constexpr uint32_t kMostSkill = 15;
    constexpr uint32_t kHeldTurn = 0x257; // (a whole number of seconds would count the digit on the screen down once more)
    constexpr int kKept = 10, kNearlyOut = 10;
    enum Aids : unsigned { kInfinitePoints, kNearlyBroke, kNoHurry };

    void SetLong(Board &b, uint32_t address, uint32_t value) {
        SetWord(b, address, static_cast<uint16_t>(value >> 16));
        SetWord(b, address + 2, static_cast<uint16_t>(value));
    }

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int Points(const Board &b, uint32_t whose) {
        return static_cast<int16_t>(Word(b, whose));
    }
    bool Playing(Board &b) {
        return InGame(b) && (Points(b, kMine) != 0 || Points(b, kTheirs) != 0);
    }
    int CurrentOpponent(const Board &b) {
        const uint32_t opponent = Long(b, kOpponent);
        return InGame(b) && opponent < kOpponents ? static_cast<int>(opponent) : -1;
    }

    // Start at opponent: a new game's first opponent is the chosen one, as good as they would be there
    bool NewGame(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want > 0 && want < kOpponents) {
            const uint32_t skill = Long(b, kSkill) + static_cast<uint32_t>(want);
            SetLong(b, kOpponent, static_cast<uint32_t>(want));
            SetLong(b, kSkill, skill < kMostSkill ? skill : kMostSkill);
        }
        return false;
    }
    bool Turn(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (sports::AidOn(b, kNoHurry) && Long(b, kTurnClock) < kHeldTurn) {
            SetLong(b, kTurnClock, kHeldTurn);
        }
        return false;
    }

    // The CD game's music: the cartridge has none, and still asks for it (001B80). The custom soundtrack answers.
    bool Track(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const uint32_t what = c.d[0] >> 8 & 3u, track = c.d[0] & 0xFFu; // (the track in decimal digits)
        if (what <= 1) {
            b.soundtrack.Track(static_cast<uint8_t>((track >> 4) * 10 + (track & 15)), b.frame);
        } else if (what == 2) {
            b.soundtrack.Track(0, b.frame);
        }
        return false;
    }

    void InfinitePoints(Board &b) {
        if (Playing(b) && Points(b, kMine) < kKept) {
            SetWord(b, kMine, kKept);
        }
    }
    void NearlyBroke(Board &b) {
        if (Playing(b) && Points(b, kTheirs) > kNearlyOut) {
            SetWord(b, kTheirs, kNearlyOut);
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        f.stages = {"Opponent 1", "Opponent 2", "Opponent 3", "Opponent 4", "Opponent 5",
                    "Opponent 6", "Opponent 7", "Opponent 8", "Opponent 9"};
        f.stageLabel = "Start at opponent";
        f.stageHelp = "A new game's first opponent is the one chosen (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kNewGamePc, "newgame", NewGame);
                AddHook(kTrackPc, "track", Track);
                AddHook(kCallPc, "call", Turn);
                AddHook(kThrowPc, "throw", Turn);
                AddHook(kChoicePc, "choice", Turn);
            }
        };
        f.stage = CurrentOpponent;
        f.playing = Playing;
        f.aids = {{"infinite_points", "Infinite points", "Your points never run out.", InfinitePoints},
                  {"nearly_broke", "Opponent nearly broke", "The opponent has 1,000 points: one winning hand ends the match.", NearlyBroke},
                  {"no_hurry", "Take your time", "The clock of a turn never runs out.", nullptr}};
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::Tracks, 0, 0, 2, 24};
        g.soundtrack.effects = 0x155554; // (the even ones from 4 to 22: not seen asked for)
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
