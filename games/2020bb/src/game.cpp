// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// 2020 Super Baseball (1991, SNK): facts for the arcade sports toolkit (runtime/sports.h).
//
// Work RAM notes (base a5 = 0x108000; found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x1000A2 (u8)          : how it is played: bit 7 = 1P against 2P (off: the league, the computer the other side)
//   0x10428E (BCD)         : the clock: hours or 0, minutes, seconds, then the frames of the second left (00AA9E counts down)
//   0x1042BA, 0x1042FA     : each side's 16 players (addresses of their objects)
//   0x104342, 0x104344 (u16) : each side's team: 0-5 the Exciting League's six, 6-11 the Fighting League's
//   0x1043BE, 0x1043C2     : each side's object; 0x1043C6 the umpire's, 0 until a game is set up
//   The umpire's object    : +42 (u8) the outs, +43 (u8) the half innings played (odd: the bottom), +44, +45 (u8) each side's
//                            runs (003C82)
//   A side's object's +35 and a player's +34: bit 7 = the computer's (002866, 0031A2)
//   0x105BD2 (u8)          : the wheel of the computer's teams, 0 to 5, stepped at 014A76
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "ngcd.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using sports::Byte;
    using sports::Long;
    using sports::SetByte;
    using sports::Word;

    constexpr uint32_t kHow = 0x1000A2;
    constexpr uint8_t kTwoPlayers = 0x80;
    constexpr uint32_t kClock = 0x10428E;
    constexpr uint32_t kPlayers = 0x1042BA, kTeams = 0x104342, kSides = 0x1043BE, kUmpire = 0x1043C6;
    constexpr uint32_t kOuts = 0x42, kRuns = 0x44;
    constexpr uint32_t kFirstTeam = 0x105BD1, kFirstLeague = 0x105BCF; // 1P's team of the league's six; the league
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr int kLeague = 6;

    // The wheel of the computer's teams steps to the one in D0; the object's +40 is the frames it has left
    constexpr uint32_t kWheelPc = 0x014A76;

    bool WorkRam(uint32_t at) {
        return at >= 0x100000 && at < 0x10F000;
    }

    uint32_t Umpire(const Board &b) {
        const uint32_t at = Long(b, kUmpire);
        return WorkRam(at) ? at : 0;
    }

    bool InMatch(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1) && Umpire(b) != 0;
    }

    // (the whole game, the changes of side too: a match replay is one file a game)
    bool Playing(Board &b) {
        return InMatch(b);
    }

    void Lives(const Board &b, int out[2]) {
        const uint32_t umpire = Umpire(b);
        out[0] = umpire ? Byte(b, umpire + kRuns) : 0;
        out[1] = umpire ? Byte(b, umpire + kRuns + 1) : 0;
    }

    int Round(const Board &b) {
        return InMatch(b) ? 1 : 0;
    }

    // (the two teams: the league goes on to the next one)
    int Match(const Board &b) {
        return InMatch(b) ? ((Word(b, kTeams) & 15) << 8 | (Word(b, kTeams + 2) & 15)) + 1 : 0;
    }

    // The other side to a person: the game is then one of 1P against 2P
    void GivenToPerson(Board &b, int side) {
        if ((side != 0 && side != 1) || !InMatch(b)) {
            return;
        }
        const uint32_t n = static_cast<uint32_t>(side);
        const auto person = [&](uint32_t at) { SetByte(b, at, static_cast<uint8_t>(Byte(b, at) & 0x7F)); };
        SetByte(b, kBiosPlayers + n, 1);
        SetByte(b, kHow, static_cast<uint8_t>(Byte(b, kHow) | kTwoPlayers));
        if (const uint32_t at = Long(b, kSides + n * 4); WorkRam(at)) {
            person(at + 0x35);
        }
        for (uint32_t i = 0; i < 16; i++) {
            if (const uint32_t at = Long(b, kPlayers + n * 0x40 + i * 4); WorkRam(at)) {
                person(at + 0x34);
            }
        }
    }

    // The clock's frame never runs out, so neither does its second
    void InfiniteTime(Board &b) {
        if (InMatch(b) && (Byte(b, kClock) | Byte(b, kClock + 1) | Byte(b, kClock + 2)) != 0) {
            SetByte(b, kClock + 3, 0x3A);
        }
    }

    void NoOuts(Board &b) {
        if (InMatch(b) && Byte(b, Umpire(b) + kOuts) < 3) {
            SetByte(b, Umpire(b) + kOuts, 0);
        }
    }

    // Start against: the wheel's last step is to the team chosen, of the league being played
    bool WheelSteps(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want >= 0 && want < kLeague * 2 && Word(b, c.a[4] + 0x40) == 4 && (want >= kLeague) == (Byte(b, kFirstLeague) != 0) &&
            want % kLeague != Byte(b, kFirstTeam)) {
            c.d[0] = (c.d[0] & 0xFFFFFF00) | static_cast<uint32_t>(want % kLeague);
        }
        return false;
    }

    int Opponent(const Board &b) {
        return InMatch(b) ? Word(b, kTeams + 2) & 15 : -1;
    }

    sports::Facts Facts() {
        sports::Facts f;
        f.stages = {"American Dreams", "Tokyo Samurais",  "Naples Seagulls",  "Taiwan Megapowers", "Korea Dragoon",  "Battle Angels",
                    "Battle Heroes",   "Ninja Black Sox", "Aussie Battlers", "Mechanical Brains", "Metal Slashers", "Tropical Girls"};
        f.stageLabel = "Start against";
        f.stageHelp = "A new league's first game is against the team chosen (Off: one the game draws). The first six are the "
                      "Exciting League's, the others the Fighting League's: one of the other league, or your own team, does nothing.";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kWheelPc, "the wheel of teams", WheelSteps);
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
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x6AEC, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
