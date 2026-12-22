// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Goal! Goal! Goal! (Visco, 1995). The match clock is three digits and a frame counter.
// The goals are words, kept across the replay of a goal. Only the match itself counts,
// not the attract game, the team draw or the entry of a name.
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"

#include <algorithm>
#include <cstdlib>

namespace neogecomp {
namespace {
    using namespace sports;

    constexpr uint32_t kMode = 0x10FDAF, kPlayers = 0x10FDB6;
    constexpr uint32_t kSides = 0x100A36, kTeams = 0x100A20, kGame = 0x100AFC;
    constexpr uint32_t kClock = 0x1004E0, kGoals = 0x1004F0;
    constexpr uint32_t kCamera = 0x100250, kObjects = 0x100C00;

    bool InMatch(const Board &b) {
        // During a dead ball the run flag drops, but the remaining digits stay intact.
        return b.l.cartVectors && Byte(b, kMode) == 2 && (Word(b, kSides) & 3) && Word(b, 0x100200) == 2 &&
               (Word(b, kClock + 2) || Word(b, kClock + 4));
    }

    // The opening opponents come from the initials. Override the copied team after 2898,
    // leaving the initials, later rounds and a second person's choice alone.
    bool Draw(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int team = TargetStage(b);
        if (team >= 0 && team < 28 && Byte(b, kMode) == 2 && Word(b, kGame) == 0 &&
            (Word(b, kSides) & 3) == 1) {
            SetWord(b, kTeams + 4, static_cast<uint16_t>(team));
        }
        return false;
    }

    int Unseen(Board &b, int) {
        if (InMatch(b) || b.frame >= 5000) return -1;
        if (b.frame < 1000) return 0;
        const auto t = (b.frame - 1000) % 40;
        if (Byte(b, kMode) != 2 || !Byte(b, kPlayers)) {
            return t < 4 ? kUnseenCoin : t >= 16 && t < 20 ? kUnseenStart : 0;
        }
        return t < 4 ? static_cast<int>(kInButton1) : 0;
    }

    // D0CC compares the absolute distance from the contact point to the ball
    // with 16 on both axes. Convert the two edges with the pitch perspective
    // used at C100. This is display data only, never written to the board.
    struct Touch {
        const Board *board = nullptr;
        uint64_t frame = 0;
        std::vector<HitBox> boxes;
    };
    Touch touches[3];

    bool Contact(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        const uint32_t player = c.a[1];
        if (!InMatch(b) || player < kObjects || player >= kObjects + 22 * 16) return false;
        const int x = SWord(b, 0x100280) + static_cast<int16_t>(c.d[2]);
        const int y = SWord(b, 0x100282) + static_cast<int16_t>(c.d[3]);
        const int depth = std::clamp(0x37E - SWord(b, 0x10028C), 0, 0x37E);
        auto screen = [&](int pos) {
            const int distance = 0x540 - pos;
            const int shift = ((std::abs(distance) * 0x9100) >> 13) * depth / 10000;
            return static_cast<float>(pos + (distance < 0 ? -shift : shift) - SWord(b, kCamera));
        };
        const float cy = y - SWord(b, kCamera + 2) + 40;
        Touch &t = touches[(b.frame + 1) % 3];
        if (t.board != &b || t.frame != b.frame + 1) {
            t.board = &b;
            t.frame = b.frame + 1;
            t.boxes.clear();
        }
        t.boxes.push_back({screen(x - 15), cy - 15, screen(x + 15), cy + 15, HitBox::Attack,
                           static_cast<uint8_t>(player >= kObjects + 11 * 16)});
        return false;
    }

    // The ball contact test at D086 uses pitch coordinates. Draw at the projected X
    // the sprite routine BABC uses (+C), with the pitch scrolled by the camera.
    void Boxes(const Board &b, std::vector<HitBox> &out) {
        if (!InMatch(b)) return;
        const Touch &t = touches[b.frame % 3];
        if (t.board == &b && t.frame == b.frame) out.insert(out.end(), t.boxes.begin(), t.boxes.end());
        auto point = [&](uint32_t x, uint32_t y, HitBox::Kind kind, uint8_t side) {
            const float px = SWord(b, x) - SWord(b, kCamera);
            const float py = SWord(b, y) - SWord(b, kCamera + 2) + 40;
            if (px >= -4 && px < 324 && py >= -4 && py < 228) {
                out.push_back({px - 3, py - 3, px + 3, py + 3, kind, side});
            }
        };
        for (unsigned i = 0; i < 22; ++i) {
            const uint32_t p = kObjects + 16 * i;
            if (Byte(b, p) & 0x80) point(p + 12, p + 4, i < 11 ? HitBox::Ship : HitBox::Body, i < 11 ? 0 : 1);
        }
        point(0x100288, 0x100282, HitBox::Bullet, 0);
    }

    Facts MakeFacts() {
        Facts f;
        f.stages = {"USA", "Mexico", "Colombia", "Bolivia", "Holland", "Belgium", "Ireland", "Spain",
                    "Morocco", "Brazil", "Argentina", "Germany", "Switzerland", "Nigeria", "Italy", "Cameroon",
                    "Norway", "Sweden", "Bulgaria", "Romania", "Greece", "Saudi Arabia", "Russia", "Korea",
                    "Japan", "France", "England", "Uruguay"};
        f.stageLabel = "Start against";
        f.stageHelp = "Choose the first opponent in a one-player cup. Off keeps the game's draw.";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(0x00D0CC, "ball contact", Contact);
                AddHook(0x00289C, "first opponent", Draw);
            }
        };
        f.stage = [](const Board &b) { return InMatch(b) ? Word(b, kTeams + 4) : -1; };
        f.unseenTo = Unseen;
        f.playing = [](Board &b) { return InMatch(b); };
        f.lives = [](const Board &b, int out[2]) {
            out[0] = Word(b, kGoals);
            out[1] = Word(b, kGoals + 2);
        };
        f.round = [](const Board &b) { return InMatch(b) ? 1 : 0; };
        f.match = [](const Board &b) {
            return InMatch(b) ? 1 + (Word(b, kGame) << 10) + (Word(b, kTeams) << 5) + Word(b, kTeams + 4) : 0;
        };
        f.givenToPerson = [](Board &b, int side) {
            if (side != 0 && side != 1) return;
            SetByte(b, kPlayers + side, 1);
            SetWord(b, kSides, Word(b, kSides) | (1u << side));
        };
        f.infiniteTime = [](Board &b) {
            if (InMatch(b) && Word(b, kClock) == 1) SetByte(b, kClock + 5, 60);
        };
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Ship | 1u << HitBox::Body | 1u << HitBox::Bullet | 1u << HitBox::Attack;
        f.boxNames = {{HitBox::Ship, "First team", "Player positions on the first team."},
                      {HitBox::Body, "Second team", "Player positions on the second team."},
                      {HitBox::Attack, "Reach", "Where a player is testing for contact with the ball."},
                      {HitBox::Bullet, "Ball", "The ball's position, including its height."}};
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(MakeFacts());
        // The sound driver indexes its type table with the entire command byte
        // at 0188. Type 2 selects music (019A), 20 is the stop command.
        // 29 to 2B follow the crowd during play. Keep these with the effects.
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x5018, 0, 0, 0x29, 0x20, 0};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        return g;
    }();
    return game;
}
} // namespace neogecomp
