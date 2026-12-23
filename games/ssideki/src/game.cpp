// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Super Sidekicks (1992, SNK): facts for the arcade sports toolkit (runtime/sports.h).
//
// Work RAM notes (found from RAM logs of a scripted match and the game's 68000 code; a5 = 108000 in the code):
//   0x104300 (u32)         : the game's flow task: its next routine (0x00CCB4 while the ball is in play)
//   0x108ED2 (u16 BCD)     : the match clock, minutes and seconds (counted down at 0x00CE22 once a second of play;
//                            0x108ED4 holds the length it is set to), 0x108EDC (u8) the frames of the second so far
//   0x1090F2, 0x1090F3     : each team's goals (BCD, added at 0x00DD78 and 0x00DE24)
//   0x108EC8, 0x108EC9     : each side's team, 0 Japan to 12 the Super Sidekicks team (copied at 0x00C5B6 to 0x108D46, 0x108D56 as the match is set up)
//   0x108ECA (u8)          : the match of the cup, from 0 (0x01196A counts it)
//   0x108D47, 0x108D57     : 1 = the computer plays this side
//   0x108D6E (u32)         : the ball's object; objects are 0x100 long from 0x107300: the ball, its shadow, the
//                            keeper and ten players a side, each with its name at +0x10 (BALL, KEPR A, PLAY A)
//     +0x18 (s16) across the pitch, +0x1C (s16) down it, +0x20 (s16) height, +0x41 bit 4 = off the picture,
//     +0x44 (u8) the way it faces, +0x68, +0x6C (s16) where it is on the picture (0x0001DB06 turns the three into
//     those: wider the nearer the bottom, less the height and the camera at 0x108CD6, 0x108CDA)
//   0x10FDAF (u8)          : the BIOS's mode (2 a game), 0x10FDB6, 0x10FDB7 (u8) a person plays each side
//   0x0001DA86             : makes a reach box from a table (a0) for the object a4: six words, across, down and up, by the
//                            way it faces (eight of them, 12 bytes each), added to its place. 0x0001DAC4 tests another
//                            object's place in it (tackles, the shot at the ball, the keeper's save)
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "ngcd.h"

#include <algorithm>

namespace neogecomp {

namespace {
    using sports::Byte;
    using sports::SetByte;
    using sports::SWord;
    using sports::Word;

    constexpr uint32_t kClock = 0x108ED2, kClockFrames = 0x108EDC;
    constexpr uint32_t kGoals = 0x1090F2;
    constexpr uint32_t kTeams = 0x108EC8, kCupMatch = 0x108ECA;
    constexpr uint32_t kComputer = 0x108D47; // (and 0x108D57: ten on)
    constexpr uint32_t kBall = 0x108D6E, kCameraX = 0x108CD6, kCameraY = 0x108CDA;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kObjects = 0x107300, kObjectSize = 0x100;
    constexpr int kTeamsToChoose = 13;

    uint32_t LongAt(const Board &b, uint32_t a) {
        return static_cast<uint32_t>(sports::Word(b, a)) << 16 | sports::Word(b, a + 2);
    }

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2;
    }

    // The pitch is up: the ball's object is where its pointer says and has its name
    bool OnPitch(const Board &b) {
        const uint32_t ball = LongAt(b, kBall);
        return ball >= 0x100000 && ball < 0x110000 && LongAt(b, ball + 0x10) == 0x42414C4C /* BALL */;
    }

    bool InMatch(const Board &b) {
        return InGame(b) && OnPitch(b) && Word(b, kClock) != 0;
    }

    // (the whole match, the dead balls too: a match replay is one file a match, not one a kick-off)
    bool Playing(Board &b) {
        return InMatch(b);
    }

    int FromBcd(uint16_t v) {
        return (v >> 12) * 1000 + (v >> 8 & 15) * 100 + (v >> 4 & 15) * 10 + (v & 15);
    }

    void Lives(const Board &b, int out[2]) {
        out[0] = FromBcd(Byte(b, kGoals));
        out[1] = FromBcd(Byte(b, kGoals + 1));
    }

    int Round(const Board &b) {
        return InMatch(b) ? 1 : 0;
    }

    // (the teams and the match of the cup: the cup goes on to its next match, and a rematch is a new file)
    int Match(const Board &b) {
        return InMatch(b) ? (Byte(b, kCupMatch) << 16 | Byte(b, kTeams) << 8 | Byte(b, kTeams + 1)) + 1 : 0;
    }

    void GivenToPerson(Board &b, int side) {
        if (side == 0 || side == 1) {
            SetByte(b, kBiosPlayers + static_cast<uint32_t>(side), 1);
            SetByte(b, kComputer + static_cast<uint32_t>(side) * 0x10, 0);
        }
    }

    // The second does not count: 0x00CE22 adds a frame to this one a frame, and takes a second from the clock at 60
    void InfiniteTime(Board &b) {
        if (Playing(b)) {
            SetByte(b, kClockFrames, 0);
        }
    }

    // ---- The boxes ----
    // 0x0001DB06: an object's place on the picture, from its place on the pitch (across x, down y, height z)
    void Project(const Board &b, int x, int y, int z, float &sx, float &sy) {
        int d0 = x - 0x500;
        const int g = ((static_cast<uint32_t>(y) & 0xFFFF) * 0x97B5 >> 16) + 0xD55;
        const int d6 = (static_cast<int>((static_cast<uint32_t>(g & 0xFFFF) * static_cast<uint32_t>(std::abs(d0)) << 4) >> 16)) & 0xFFFF;
        d0 = d0 >= 0 ? 0x500 + d6 : 0x500 - d6;
        sx = static_cast<float>(d0 - SWord(b, kCameraX));
        sy = static_cast<float>(y - SWord(b, kCameraY) - z);
    }

    struct Reach {
        uint64_t frame = ~0ull;
        std::vector<HitBox> boxes;
    };
    Reach g_reach[4];

    // The place on the 320x224 picture (found from the ball's own, +0x68, +0x6C)
    constexpr float kLeft = 0, kTop = -16;

    // (the team's keeper and its ten players: the second team's are in 0x104400-0x104F00 and the keeper at 0x108000)
    bool RightTeam(uint32_t o) {
        return o < 0x105000 || o == 0x108000;
    }

    void AddReach(const Board &b, uint32_t obj, const int16_t t[6], std::vector<HitBox> &out) {
        const int x = SWord(b, obj + 0x18), y = SWord(b, obj + 0x1C), z = SWord(b, obj + 0x20);
        float ax, ay, bx, by;
        Project(b, x + t[0], y + t[2], z + t[5], ax, ay);
        Project(b, x + t[1], y + t[3], z + t[4], bx, by);
        out.push_back({std::min(ax, bx) + kLeft, std::min(ay, by) + kTop, std::max(ax, bx) + kLeft, std::max(ay, by) + kTop,
                       HitBox::Attack, static_cast<uint8_t>(RightTeam(obj) ? 1 : 0)});
    }

    // The game makes a reach box (0x0001DA86): the one for this frame, kept until it is drawn
    bool ReachMade(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (!InMatch(b)) {
            return false;
        }
        const uint64_t frame = b.frame + 1;
        Reach &r = g_reach[frame % std::size(g_reach)];
        if (r.frame != frame) {
            r.frame = frame;
            r.boxes.clear();
        }
        const uint32_t obj = c.a[4];
        const uint32_t way = Byte(b, obj + 0x44) & 7;
        const uint32_t at = c.a[0] + way * 12;
        int16_t t[6];
        for (int i = 0; i < 6; i++) {
            const uint32_t a = at + static_cast<uint32_t>(i) * 2;
            t[i] = a + 2 <= b.program.size() ? static_cast<int16_t>(b.program[a] << 8 | b.program[a + 1]) : 0;
        }
        AddReach(b, obj, t, r.boxes);
        return false;
    }

    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InMatch(b)) {
            return;
        }
        // The ball and the players as the game's tests see them: a point each
        // (the ball, then the objects of the team on the right, then the left's)
        for (uint32_t n = 0; n < 1 + 12 + 11 + 1; n++) {
            const uint32_t o = n == 0    ? kObjects
                               : n <= 12 ? 0x104400 + (n - 1) * kObjectSize
                               : n <= 23 ? 0x107500 + (n - 13) * kObjectSize
                                         : 0x108000;
            const uint32_t name = LongAt(b, o + 0x10);
            const bool ball = name == 0x42414C4C && Word(b, o + 0x14) == 0;
            const bool keeper = name == 0x4B455052, player = name == 0x504C4159;
            if (!(ball || keeper || player) || LongAt(b, o) == 0 || (Byte(b, o + 0x41) & 0x10)) {
                continue;
            }
            if (ball && LongAt(b, o + 0x14) != 0 && Word(b, o + 0x18) == 0) {
                continue;
            }
            float sx, sy;
            Project(b, SWord(b, o + 0x18), SWord(b, o + 0x1C), SWord(b, o + 0x20), sx, sy);
            const float r = ball ? 3.0f : 2.0f;
            const bool b2 = RightTeam(o);
            out.push_back({sx - r + kLeft, sy - r + kTop, sx + r + kLeft, sy + r + kTop,
                           ball ? HitBox::Bullet : (b2 ? HitBox::Body : HitBox::Ship), static_cast<uint8_t>(b2 ? 1 : 0)});
        }
        for (const Reach &r : g_reach) {
            if (r.frame == b.frame || r.frame == b.frame + 1) {
                out.insert(out.end(), r.boxes.begin(), r.boxes.end());
            }
        }
    }

    // ---- Start against a team, and Begin at the stage ----
    bool OpponentHook(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want >= 0 && want < kTeamsToChoose && Byte(b, kCupMatch) == 0) {
            SetByte(b, kTeams + 1, static_cast<uint8_t>(want));
        }
        return false;
    }

    int CurrentOpponent(const Board &b) {
        return InMatch(b) ? Byte(b, kTeams + 1) : -1;
    }

    // To the match chosen: coin, Start, the mode, the team (the player's own choice), then the match is set up
    int UnseenTo(Board &b, int) {
        if (b.frame >= 4000 || InMatch(b)) {
            return -1;
        }
        if (b.frame < 800) {
            return 0;
        }
        const uint64_t t = (b.frame - 800) % 40;
        if (Byte(b, kBiosPlayers) == 0) {
            return t < 4 ? kUnseenCoin : t >= 16 && t < 20 ? kUnseenStart : 0;
        }
        return t < 4 ? static_cast<int>(kInButton1) : 0;
    }

    sports::Facts Facts() {
        sports::Facts f;
        f.stages = {"Japan", "Argentina", "England", "USA", "Germany", "France", "South Korea", "Netherlands",
                    "Spain", "Italy", "Brazil", "Mexico", "Super Sidekicks team"};
        f.stageLabel = "Start against";
        f.stageHelp = "The team the computer plays in the first match of a new game (Off: as the cup has it). Use Begin at the "
                      "stage above to jump straight there now.";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(0x00C5AA, "match set up", OpponentHook);
                AddHook(0x01DA86, "reach box made", ReachMade);
            }
        };
        f.stage = CurrentOpponent;
        f.playing = Playing;
        f.unseenTo = UnseenTo;
        f.lives = Lives;
        f.round = Round;
        f.match = Match;
        f.givenToPerson = GivenToPerson;
        f.infiniteTime = InfiniteTime;
        f.boxes = ReadBoxes;
        f.boxKinds = 1u << HitBox::Ship | 1u << HitBox::Body | 1u << HitBox::Bullet | 1u << HitBox::Attack;
        f.boxNames = {
            {HitBox::Ship, "Left team", "The players of the team on the left of the score, where the game tests them: a point each."},
            {HitBox::Body, "Right team", "The players of the team on the right of the score, where the game tests them: a point each."},
            {HitBox::Bullet, "Ball", "The ball, the point the game tests against a player's reach."},
            {HitBox::Attack, "Reach", "How far a player reaches for the ball, a tackle or a shot, on the frames the game tests it."},
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        // (SNK's sound driver: its command-type table in M1, type 2 the music; 20 stops it, 0A fades it)
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x557F, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B;
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
