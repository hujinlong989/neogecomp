// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Power Spikes II: its facts for the sports games' toolkit (runtime/sports.h): the first opponent of one's choice, a clock
// that waits, match replays, and taking over a side.
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of scripted games):
//   0x102C82 (u32) : what the game is doing: 5 the selects, 7 to 9 a match, 8 and 9 between two points (02AF08)
//   0x102728 (u32) : the match's record:
//     +00 (u16) the matches won so far (02AF6E, 02BD26); +1C, +1E (u16) the sets each side has won
//     +20, +22 (u16) the points; +2E, +30 (u16) the Hyper League's strength left, 60 full (02B1C8)
//     +3A (u16) the league: 00, 10 the World Leagues, 20 the Hyper League; +3C, +3E (u16) the teams, the league and 0 to 7
//   0x102B4A, 4C, 4E (u16) : the Hyper League's clock: minutes, seconds, 60ths (04B2B4)
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "ngcd.h"
#include "songs.h"

#include <string>

namespace neogecomp {

namespace {
    using sports::Byte;
    using sports::Long;
    using sports::SetByte;
    using sports::SetWord;
    using sports::Word;

    constexpr uint32_t kDoing = 0x102C82, kRecord = 0x102728, kMinutes = 0x102B4A, kSeconds = 0x102B4C;
    constexpr uint32_t kWon = 0x00, kSets = 0x1C, kPoints = 0x20, kStrength = 0x2E, kLeague = 0x3A, kTeams = 0x3C;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kTeamsPickedPc = 0x02B2DE; // both teams known (02AD2A picks the computer's)
    constexpr int kTeamsListed = 8;

    // The match's record, 0 where there is none
    uint32_t Record(const Board &b) {
        const uint32_t record = Long(b, kRecord);
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 && record >= 0x100000 && record < 0x10F000 ? record : 0;
    }
    bool Playing(Board &b) {
        return Record(b) != 0 && Long(b, kDoing) >= 7 && Long(b, kDoing) <= 9;
    }
    void Lives(const Board &b, int out[2]) {
        const uint32_t record = Record(b);
        for (uint32_t side = 0; side < 2; side++) {
            out[side] = record == 0 ? 0
                                    : Word(b, record + kSets + side * 2) * 1000 +
                                          Word(b, record + (Word(b, record + kLeague) >= 0x20 ? kStrength : kPoints) + side * 2);
        }
    }
    int Round(const Board &b) {
        const uint32_t record = Record(b);
        return record != 0 ? 1 + Word(b, record + kSets) + Word(b, record + kSets + 2) : 0;
    }
    int Match(const Board &b) {
        const uint32_t record = Record(b);
        return record != 0 ? 1 + Word(b, record + kWon) : 0;
    }
    void GivenToPerson(Board &b, int side) {
        if ((side == 0 || side == 1) && Record(b) != 0) {
            SetByte(b, kBiosPlayers + static_cast<uint32_t>(side), 1);
        }
    }

    // First opponent: the team the computer picked for the first match becomes the one chosen, of the same league
    bool TeamsPicked(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        const uint32_t record = Record(b);
        const bool one = Byte(b, kBiosPlayers) == 1, two = Byte(b, kBiosPlayers + 1) == 1;
        if (want >= 0 && want < kTeamsListed && record != 0 && one != two && Word(b, record + kWon) == 0) {
            const uint32_t own = record + kTeams + (one ? 0u : 2u), other = record + kTeams + (one ? 2u : 0u);
            const uint16_t team = static_cast<uint16_t>((Word(b, record + kLeague) & 0x30) + want);
            if (Word(b, own) != team) {
                SetWord(b, other, team);
            }
        }
        return false;
    }

    void InfiniteTime(Board &b) {
        if (Playing(b) && Word(b, Record(b) + kLeague) >= 0x20 && Word(b, kMinutes) == 0 && Word(b, kSeconds) < 30) {
            SetWord(b, kSeconds, 30);
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 1; i <= kTeamsListed; i++) {
            f.stages.push_back("Team " + std::to_string(i));
        }
        f.stageLabel = "First opponent";
        f.stageHelp = "The first match of a game for one is against this team of the league picked, in the order of the team select "
                      "(Off, or one's own team: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kTeamsPickedPc, "teams picked", TeamsPicked);
            }
        };
        f.infiniteTime = InfiniteTime;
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
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0x20, 0x40, 0x0B, 0};
        g.soundtrack.noopZero = true;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
