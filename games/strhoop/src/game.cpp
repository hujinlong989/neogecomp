// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Street Hoop (1994, Data East; Street Slam in the USA, Dunk Dream in Japan): facts for the arcade sports toolkit
// (runtime/sports.h).
//
// Work RAM notes (found from RAM logs of scripted games, each checked in the game's 68000 code):
//   0x101A4E (u16)  : what the game is doing: 4 team select (0x01F6BE), 5 a half played (0x0016D8), 6 the half over
//                     (0x001752), 8 the next one set up, 9 the continue offered (0x001D3E)
//   0x101A48 (u16)  : the half (1, 2; 0x001962 counts it), 0x101A4A (u16): the match of a one-player game (0x00198C)
//   0x101A52 (u16)  : the clock, BCD minutes and seconds; 0x101A54 (u8) tenths; 0x101A55 (u8) frames left of the tenth
//                     (0x005948 counts them, and the clock with them)
//   0x101A0A, 0x101A0E (u16 BCD) : each side's score (compared at 0x01E7BE)
//   0x101A5A, 0x101A5C (u16)     : each side's SUPER SHOT gauge, full at C000 (the attract show's, 0x0013FE)
//   0x10E072 (u16)  : the court, 8 to 50 in steps of 8 (the five courts, twice), chosen at 0x01FC38 before the half is set up (0x02715E)
//   0x10E2DA, 0x10E2DC (u16)     : each side's team
//   0x100A3E, 3F (u8) : each side's state as the game keeps it (1 a person plays); 0x100A16, 17 as it was the frame
//                     before: a side become 1 since is a player joining, and begins a new game (0x00298C)
//   0x101C6E + 0x200 n : the players, three a side, then the ball (0x10286E)
//     +0x04 (u8) bit 5 = can touch and be touched, +0x0A (u16) frame (bit 15 = turned round), +0x10 (u16) across the
//     court, +0x14 (u16) down the court, +0x18 (u16) height, +0x1C (u16) turned round, +0x44 (u16) not 0 = touches
//     nothing, +0x46 (u16) side (1, 2; 3 the ball), +0x17F (u8) 1 = a person plays its side (0x010DE0, 0x014248)
//   0x101A38, 0x101A3C (u16) : the picture's left and top (0x002B4C)
//   ROM 0x0C8000    : each frame's boxes (0x02E8A2): how many less one (negative: none), then for each its middle
//                     (across, down the court, height), its half sizes, what it does and what is done to it
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "ngcd.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using sports::Byte;
    using sports::SetByte;
    using sports::SetWord;
    using sports::SWord;
    using sports::Word;

    constexpr uint32_t kState = 0x101A4E, kHalf = 0x101A48, kMatch = 0x101A4A;
    constexpr uint32_t kClock = 0x101A52, kClockFrames = 0x101A55;
    constexpr uint32_t kScore = 0x101A0A, kGauge = 0x101A5A;
    constexpr uint32_t kCourt = 0x10E072, kTeams = 0x10E2DA;
    constexpr uint32_t kSideState = 0x100A3E, kSideBefore = 0x100A16;
    constexpr uint32_t kObjects = 0x101C6E, kObjectSize = 0x200, kPlayers = 6, kBall = 6;
    constexpr uint32_t kBallState = 0x10E21E;
    constexpr uint32_t kCameraX = 0x101A38, kCameraY = 0x101A3C;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kBoxTable = 0x0C8000;
    constexpr uint16_t kGaugeFull = 0xC000;
    constexpr int kCourts = 5;
    constexpr uint16_t kTeamSelect = 4, kHalfPlayed = 5, kHalfOver = 6;

    // A person's game (the BIOS's mode 2; 1 is the attract show), the BIOS done with its RAM test
    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2;
    }

    bool InMatch(const Board &b) {
        const uint16_t state = Word(b, kState);
        return InGame(b) && (state == kHalfPlayed || state == kHalfOver) && Word(b, kHalf) != 0;
    }

    bool Playing(Board &b) {
        return InMatch(b) && Word(b, kState) == kHalfPlayed && (Word(b, kClock) | Word(b, kClock + 2)) != 0;
    }

    // As a half is set up: a new game's first match has the court chosen, both halves
    bool CourtHook(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want >= 0 && want < kCourts && InGame(b) && Word(b, kMatch) <= 1) {
            SetWord(b, kCourt, static_cast<uint16_t>((want + 1) * 8));
        }
        return false;
    }

    int CurrentCourt(const Board &b) {
        const int court = Word(b, kCourt) / 8 - 1;
        return InMatch(b) && court >= 0 ? court % kCourts : -1;
    }

    // To the team select (the player's own choice; the match after it is on the court chosen)
    int UnseenTo(Board &b, int) {
        if (b.frame >= 3000 || (InGame(b) && Word(b, kState) == kTeamSelect)) {
            return -1;
        }
        if (b.frame < 800) {
            return 0;
        }
        const uint64_t t = (b.frame - 800) % 40;
        if (Byte(b, kBiosPlayers) == 0) {
            return t < 4 ? kUnseenCoin : t >= 16 && t < 20 ? kUnseenStart : 0;
        }
        return t < 4 ? static_cast<int>(kInButton1) : 0; // (past How to play)
    }

    int FromBcd(uint16_t v) {
        return (v >> 12) * 1000 + (v >> 8 & 15) * 100 + (v >> 4 & 15) * 10 + (v & 15);
    }

    void Lives(const Board &b, int out[2]) {
        out[0] = FromBcd(Word(b, kScore));
        out[1] = FromBcd(Word(b, kScore + 4));
    }

    int Round(const Board &b) {
        return InMatch(b) ? Word(b, kHalf) : 0;
    }

    // (the two teams too: the winner of a two-player match goes on against the computer's first team)
    int Match(const Board &b) {
        return InMatch(b) ? (Word(b, kMatch) & 0xFF) << 16 | (Word(b, kTeams) & 0xFF) << 8 | (Word(b, kTeams + 2) & 0xFF) : 0;
    }

    void GivenToPerson(Board &b, int side) {
        if ((side != 0 && side != 1) || !InMatch(b)) {
            return;
        }
        const uint32_t s = static_cast<uint32_t>(side);
        SetByte(b, kBiosPlayers + s, 1);
        SetByte(b, kSideState + s, 1);
        SetByte(b, kSideBefore + s, 1); // (not a player joining)
        for (uint32_t n = 0; n < 3; n++) {
            SetByte(b, kObjects + (s * 3 + n) * kObjectSize + 0x17F, 1);
        }
    }

    void InfiniteTime(Board &b) {
        if (Playing(b)) {
            SetByte(b, kClockFrames, 3);
        }
    }

    void FullGauge(Board &b) {
        if (Playing(b)) {
            SetWord(b, kGauge, kGaugeFull);
            SetWord(b, kGauge + 2, kGaugeFull);
        }
    }

    uint16_t RomWord(const Board &b, uint32_t a) {
        return a + 2 <= b.program.size() ? static_cast<uint16_t>(b.program[a] << 8 | b.program[a + 1]) : 0;
    }
    int RomSWord(const Board &b, uint32_t a) {
        return static_cast<int16_t>(RomWord(b, a));
    }

    // What a box does (the first word of its two; the second is what is done to it): takes the ball, and nothing else
    constexpr uint16_t kHands = 0x0008;

    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InMatch(b)) {
            return;
        }
        const int left = SWord(b, kCameraX), top = SWord(b, kCameraY) + 16;
        for (uint32_t n = 0; n <= kBall; n++) {
            const uint32_t o = kObjects + n * kObjectSize;
            // (0x007856: no ball while it is held for a throw-in)
            if (!(Byte(b, o + 4) & 0x20u) || Word(b, o + 0x44) != 0 || (n == kBall && Word(b, kBallState) == 3)) {
                continue;
            }
            const uint16_t frame = Word(b, o + 0x0A);
            const bool turned = (Word(b, o + 0x1C) != 0) != ((frame & 0x8000u) != 0);
            const uint32_t at = kBoxTable + (frame & 0x7FFFu) * 4u;
            uint32_t box = static_cast<uint32_t>(RomWord(b, at)) << 16 | RomWord(b, at + 2);
            const int count = RomSWord(b, box) + 1;
            box += 2;
            for (int i = 0; i < count && i < 8; i++, box += 16) {
                const int across = RomSWord(b, box);
                // (the picture is seen from the front and above: down the court and height are both down and up it)
                const int x = SWord(b, o + 0x10) + (turned ? -across : across) - left;
                const int y = SWord(b, o + 0x14) + RomSWord(b, box + 2) - SWord(b, o + 0x18) - RomSWord(b, box + 4) - top;
                const int w = RomSWord(b, box + 6), h = RomSWord(b, box + 10);
                if (w <= 0 || h <= 0 || x + w < 0 || x - w >= 320 || y + h < 0 || y - h >= 224) {
                    continue;
                }
                const uint16_t does = RomWord(b, box + 12);
                const HitBox::Kind kind = n == kBall          ? HitBox::Bullet
                                          : does == kHands   ? HitBox::Guard
                                          : n < kPlayers / 2 ? HitBox::Ship
                                                             : HitBox::Body;
                out.push_back({static_cast<float>(x - w), static_cast<float>(y - h), static_cast<float>(x + w),
                               static_cast<float>(y + h), kind, 2});
            }
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        f.stages = {"Beach", "Park", "Back alley", "Hall", "Arena"};
        f.stageLabel = "Start at court";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(0x02715E, "half set up", CourtHook);
            }
        };
        f.stage = CurrentCourt;
        f.playing = Playing;
        f.unseenTo = UnseenTo;
        f.lives = Lives;
        f.round = Round;
        f.match = Match;
        f.givenToPerson = GivenToPerson;
        f.infiniteTime = InfiniteTime;
        f.aids = {{"full_gauge", "Super shot always ready",
                   "Keeps both teams' SUPER SHOT gauges full, to practise the super shots and stopping them.", FullGauge}};
        f.boxes = ReadBoxes;
        f.boxKinds = 1u << HitBox::Ship | 1u << HitBox::Body | 1u << HitBox::Bullet | 1u << HitBox::Guard;
        f.boxNames = {
            {HitBox::Ship, "Left team", "The bodies of the team on the left of the score: what the ball and the other team touch."},
            {HitBox::Body, "Right team", "The bodies of the team on the right of the score: what the ball and the other team touch."},
            {HitBox::Bullet, "Ball", "The ball, as a player's body and hands touch it."},
            {HitBox::Guard, "Hands", "Where a player catches the ball, or picks it up."},
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        // Data East's driver, as Windjammers has it: the music's table at M1 7100 (read at 0x186F)
        g.soundtrack = {Soundtrack::Driver::DataEast, 0x7100, 0, 0, 0, 0x15, 0};
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
