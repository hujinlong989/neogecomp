// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// League Bowling: its facts for the sports games' toolkit (runtime/sports.h): a game that begins at any frame, an aiming
// clock that waits, and match replays.
//
// Work RAM notes (68000 A5 = 0x108000; from the game's 68000 code, checked in RAM logs of scripted games):
//   0x101000 (0x100 each, four) : the players
//     +80 (u8) : what it is doing: 4 on for each throw; +A2 (u8) : the frame, 0 the first (00774A, 007764)
//     +1E bit 4 : its second ball; +A5, +A4 (u8) : the clock to aim by, in decimal digits: seconds, their 60ths (0049BC)
//   0x101404 (0x20 each) : their scores, a word for each frame in decimal digits, FFFF not known yet (004DAC)
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "songs.h"

#include <algorithm>
#include <string>

namespace neogecomp {

namespace {
    using sports::Byte;
    using sports::SetByte;
    using sports::SetWord;
    using sports::Word;

    constexpr uint32_t kPlayer = 0x101000, kPlayerSize = 0x100, kPlayers = 4, kScores = 0x101404, kScoresSize = 0x20;
    constexpr uint32_t kDoing = 0x80, kFrame = 0xA2, kBall = 0x1E, kSeconds = 0xA5;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kTurnPc = 0x0050C8; // a player's turn begins
    constexpr int kFrames = 10;
    constexpr uint16_t kNone = 0xFFFF;

    bool Started(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    bool Playing(Board &b) {
        for (uint32_t p = 0; p < kPlayers && Started(b); p++) {
            const uint32_t player = kPlayer + p * kPlayerSize;
            if (Byte(b, player + kDoing) >= 4 && Byte(b, player + kFrame) < kFrames) {
                return true;
            }
        }
        return false;
    }
    void Lives(const Board &b, int out[2]) {
        for (uint32_t side = 0; side < 2; side++) {
            out[side] = 0;
            for (uint32_t frame = 0; frame < kFrames; frame++) {
                const uint16_t score = Word(b, kScores + side * kScoresSize + frame * 2);
                if (score != kNone) {
                    out[side] = std::max(out[side], (score >> 8) * 100 + (score >> 4 & 15) * 10 + (score & 15));
                }
            }
        }
    }
    int Round(const Board &b) {
        return Started(b) ? 1 : 0;
    }

    // Start at frame: each player's first turn is that frame's, with nothing scored before it
    bool Turn(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        const uint32_t player = c.a[6] & 0xFFFFFF, side = (player - kPlayer) / kPlayerSize;
        if (want > 0 && want < kFrames && player >= kPlayer && side < kPlayers && Started(b) && Byte(b, player + kFrame) == 0 &&
            (Byte(b, player + kBall) & 0x10) == 0) {
            SetByte(b, player + kFrame, static_cast<uint8_t>(want));
            for (int frame = 0; frame < want; frame++) {
                SetWord(b, kScores + side * kScoresSize + static_cast<uint32_t>(frame) * 2, 0);
            }
        }
        return false;
    }

    // Take your time: the clock to aim by never runs out
    void NoHurry(Board &b) {
        for (uint32_t p = 0; p < kPlayers && Playing(b); p++) {
            const uint32_t seconds = kPlayer + p * kPlayerSize + kSeconds;
            if (Byte(b, seconds) > 0 && Byte(b, seconds) < 5) {
                SetByte(b, seconds, 5);
            }
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (int i = 1; i <= kFrames; i++) {
            f.stages.push_back("Frame " + std::to_string(i));
        }
        f.stageLabel = "Start at frame";
        f.stageHelp = "A new game starts at the frame chosen, with nothing scored before it (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kTurnPc, "turn begins", Turn);
            }
        };
        f.aids = {{"no_hurry", "Take your time", "The clock to aim by never runs out.", NoHurry}};
        f.playing = Playing;
        f.lives = Lives;
        f.round = Round;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0xAC0B, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
