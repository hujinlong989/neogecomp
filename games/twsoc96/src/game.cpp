// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Tecmo World Soccer '96 (1996, Tecmo): facts for the arcade sports toolkit (runtime/sports.h).
//
// Work RAM notes (from RAM logs of scripted matches and the game's 68000 code):
//   0x100A44 (u8)        : bits 4 and 5: a person plays the left and the right team
//   0x100A48 (u16)       : the match of a one-player cup (0 to 6)
//   0x100A54, 56 (u16)   : the two teams, numbered as Facts' stages
//   0x103EB4 (u8 x 8)    : the person's team, then the seven the computer plays, in turn (drawn at 00C02C, read at 00C09A)
//   0x1014CE, D0 (u16)   : goals; 0x1014D2, D4: those of a shoot-out
//   0x1014D6 (u16)       : the clock, minutes and seconds in BCD; 0x1014D8 (u16): the rest of the second (3C00 down to 0)
//   0x1014E2 (u8)        : bit 7 a shoot-out is on, bit 6 it is over
//   0x101518             : the 22 players, 0xA0 apart (the left team's first), then the ball at 0x1022D8:
//     +6 (s16) height, +0xA (u16) down the pitch, +0xE (u16) along it, both about 8000
//   0x104168, 6A (u16)   : the camera, the same two ways; 0x10237E (u16) how far off it is (the scales' row in the table at 07B400)
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using sports::Byte;
    using sports::SetByte;
    using sports::SetWord;
    using sports::SWord;
    using sports::Word;

    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kPeople = 0x100A44, kMatch = 0x100A48, kTeams = 0x100A54, kDrawn = 0x103EB5;
    constexpr uint32_t kGoals = 0x1014CE, kShootOutGoals = 0x1014D2, kClock = 0x1014D6, kShootOut = 0x1014E2;
    constexpr uint32_t kPlayers = 0x101518, kPlayerSize = 0xA0, kCamera = 0x104168, kFar = 0x10237E;
    constexpr int kTeamCount = 32, kDraws = 7, kPitchPlayers = 22;
    // The computer's team of the match is about to be taken from the draw
    constexpr uint32_t kDrawPc = 0x00C09A;

    bool InShootOut(const Board &b) {
        return (Byte(b, kShootOut) & 0xC0) == 0x80;
    }

    bool InMatch(const Board &b) {
        return b.l.cartVectors && b.frame >= 400 && Byte(b, kBiosMode) == 2 && (Byte(b, kPeople) & 0x30) != 0 &&
               (Word(b, kClock) != 0 || Word(b, kClock + 2) != 0 || InShootOut(b));
    }

    // The side a person does not play (the right one when people play both)
    int Opponent(const Board &b) {
        return (Byte(b, kPeople) & 0x30) == 0x20 ? 0 : 1;
    }

    int CurrentTeam(const Board &b) {
        const int team = Word(b, kTeams + 2 * static_cast<uint32_t>(Opponent(b)));
        return InMatch(b) && team < kTeamCount ? team : -1;
    }

    // The chosen team changes places with the draw's first, so that none is met twice
    bool Draw(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        const int own = Word(b, kTeams + 2 * static_cast<uint32_t>(1 - Opponent(b)));
        if (want < 0 || want >= kTeamCount || want == own || Word(b, kMatch) != 0) {
            return false;
        }
        const uint8_t first = Byte(b, kDrawn);
        for (uint32_t i = 1; i < kDraws; i++) {
            const uint8_t other = Byte(b, kDrawn + i);
            if ((other & 0x1F) == want) {
                SetByte(b, kDrawn + i, static_cast<uint8_t>((other & 0xE0) | (first & 0x1F)));
            }
        }
        SetByte(b, kDrawn, static_cast<uint8_t>((first & 0xE0) | want));
        return false;
    }

    void GivenToPerson(Board &b, int side) {
        if (side == 0 || side == 1) {
            SetByte(b, kBiosPlayers + static_cast<uint32_t>(side), 1);
            SetByte(b, kPeople, static_cast<uint8_t>(Byte(b, kPeople) | 0x10 << side));
        }
    }

    void InfiniteTime(Board &b) {
        if (InMatch(b) && Word(b, kClock) != 0) {
            SetWord(b, kClock + 2, 0x3C00);
        }
    }

    // ---- Where things are on the picture, as the game works it out for the ball's shadow (013860) ----
    struct Point {
        float x, y;
    };
    Point OnPicture(const Board &b, uint32_t thing) {
        const uint32_t down = Word(b, thing + 0xA), along = Word(b, thing + 0xE);
        // (the two scales of the camera's nearest view and its farthest, 0x40 rows away)
        const float far = static_cast<float>(Word(b, kFar) > 0x40 ? 0x40 : Word(b, kFar)) / 64.0f;
        const float scaleDown = static_cast<float>(0x5333) + far * static_cast<float>(0x2999 - 0x5333);
        const float scaleAlong = static_cast<float>(0x8A00) + far * static_cast<float>(0x4500 - 0x8A00);
        const int32_t nearer = static_cast<int32_t>((((down - 0x5101) & 0xFFFF) * 0x4EC6) >> 16);
        const int32_t across = (static_cast<int32_t>(along) - 0x8000) * nearer / 4096 + 0x8000 - Word(b, kCamera + 2);
        const int32_t below = static_cast<int32_t>(down) - SWord(b, thing + 6) - Word(b, kCamera);
        return {static_cast<float>(across) * scaleAlong / 65536.0f + 160.0f, static_cast<float>(below) * scaleDown / 65536.0f + 112.0f};
    }

    void Boxes(const Board &b, std::vector<HitBox> &out) {
        if (!InMatch(b)) {
            return;
        }
        for (uint32_t i = 0; i <= kPitchPlayers; i++) {
            const bool ball = i == kPitchPlayers, right = i >= kPitchPlayers / 2;
            const Point p = OnPicture(b, kPlayers + kPlayerSize * i);
            const float r = ball ? 5 : 3;
            if (p.x > -r && p.x < 320 + r && p.y > -r && p.y < 224 + r) {
                out.push_back({p.x - r, p.y - r, p.x + r, p.y + r, ball ? HitBox::Bullet : right ? HitBox::Body : HitBox::Ship,
                               static_cast<uint8_t>(!ball && right ? 1 : 0)});
            }
        }
    }

    // To the match: a coin and Start, then A through the choice of a team
    int UnseenTo(Board &b, int) {
        if (b.frame >= 5000 || InMatch(b)) {
            return -1;
        }
        if (b.frame < 800) {
            return 0;
        }
        const uint64_t t = (b.frame - 800) % 47;
        if (Byte(b, kBiosPlayers) == 0) {
            return t < 4 ? kUnseenCoin : t >= 16 && t < 20 ? kUnseenStart : 0;
        }
        return t < 4 ? static_cast<int>(kInButton1) : 0;
    }

    sports::Facts Facts() {
        sports::Facts f;
        f.stages = {"Italy",       "Germany", "France",   "England",      "Spain",       "Belgium",  "Netherlands",  "Russia",
                    "Romania",     "Bulgaria", "Sweden",  "Ireland",      "Switzerland", "Greece",   "Norway",       "Scotland",
                    "Brazil",      "Argentina", "Colombia", "Uruguay",    "Mexico",      "USA",      "Costa Rica",   "Canada",
                    "Nigeria",     "Cameroon", "Morocco", "Ghana",        "Saudi Arabia", "South Korea", "Japan",    "Australia"};
        f.stageLabel = "Start against";
        f.stageHelp = "The first opponent of a one-player cup. Off keeps the game's draw.";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kDrawPc, "first opponent", Draw);
            }
        };
        f.stage = CurrentTeam;
        f.unseenTo = UnseenTo;
        f.playing = [](Board &b) { return InMatch(b); };
        f.lives = [](const Board &b, int out[2]) {
            for (uint32_t side = 0; side < 2; side++) {
                out[side] = 100 * Word(b, kGoals + 2 * side) + (InShootOut(b) ? Word(b, kShootOutGoals + 2 * side) : 0);
            }
        };
        f.round = [](const Board &b) { return InMatch(b) ? 1 : 0; };
        f.match = [](const Board &b) {
            return InMatch(b) ? 1 + (Word(b, kMatch) << 10) + (Word(b, kTeams) << 5) + Word(b, kTeams + 2) : 0;
        };
        f.givenToPerson = GivenToPerson;
        f.infiniteTime = InfiniteTime;
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Ship | 1u << HitBox::Body | 1u << HitBox::Bullet;
        f.boxNames = {{HitBox::Ship, "Left team", "Where each player of the left team stands."},
                      {HitBox::Body, "Right team", "Where each player of the right team stands."},
                      {HitBox::Bullet, "Ball", "The ball, with its height."}};
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        // (the driver's table of commands at 3A17: 04 to 0E are sequences, 10 and up effects; FF stops everything)
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0x04, 0x0F, 0xFF, 0};
        g.soundtrack.noopZero = true; // (the driver takes no notice of 00)
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
