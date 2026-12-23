// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Sengoku (1991, SNK): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (68000 A5 = 0x108000; found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x100084 (u8)        : what the game does now (its routines' table is at 00135C): 2 begins a stage, 3 plays it
//   0x1000A7 (u8)        : not 0 = a game, not the demo
//   0x1000B2, 0x1000B4 (u16) : players 1's and 2's lives left, FFFF with no game
//   0x1000B6, 0x1000BA (u32) : ... and their scores, BCD
//   0x100124 (u16)       : the stage
//   0x100300, 0x100400   : the two players: +04 (u16) health, 6 when full
#include "../../../runtime/beat.h"
#include "../../../runtime/native68k.h"
#include "../../../runtime/ring.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using beat::Byte;
    using beat::FromBcd;
    using beat::Long;
    using beat::SetWord;
    using beat::Word;

    constexpr uint32_t kMode = 0x100084, kGame = 0x1000A7, kLives = 0x1000B2, kScore = 0x1000B6, kStage = 0x100124;
    constexpr uint32_t kPlayers[2] = {0x100300, 0x100400}, kHealth = 0x04;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint16_t kHealthFull = 6;
    constexpr uint64_t kBooted = 300;
    constexpr int kStages = 5; // (after them the ending)
    constexpr uint8_t kPlays = 3;

    constexpr uint32_t kBeginStagePc = 0x0047FE; // the routine that begins the stage whose number is at kStage

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 && Byte(b, kGame) != 0 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int CurrentStage(const Board &b) {
        const int stage = Word(b, kStage);
        return InGame(b) && Byte(b, kMode) == kPlays && stage < kStages ? stage : -1;
    }

    // The first stage of a new game: the one chosen (0 is only ever the first's number)
    bool BeginStage(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = beat::TargetStage(b);
        if (stage > 0 && stage < kStages && InGame(b) && Word(b, kStage) == 0) {
            SetWord(b, kStage, static_cast<uint16_t>(stage));
        }
        return false;
    }

    void InfiniteHealth(Board &b) {
        for (const uint32_t player : kPlayers) {
            const uint16_t health = Word(b, player + kHealth);
            if (CurrentStage(b) >= 0 && health > 0 && health < kHealthFull) {
                SetWord(b, player + kHealth, kHealthFull);
            }
        }
    }
    void InfiniteLives(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            if (CurrentStage(b) >= 0 && Byte(b, kBiosPlayers + side) == 1 && Word(b, kLives + side * 2) < 2) {
                SetWord(b, kLives + side * 2, 2);
            }
        }
    }

    // Widescreen: the planes' columns past the board's edges, from the maps as 008E16-009148 read them. A plane's block:
    // +0 (u16) where its first sprite's tiles are in video memory, +2 (u8) whether it is shown, +3 (u8) which map, +4, +6
    // (u16) where the picture is in it, +0E (u16) the row of tiles above the first there. A map (in work RAM): blocks of 256
    // pixels by 256, 4 down for each across, 0 for none; a block is 8 by 8 pieces, a piece 2 tiles by 2
    constexpr uint32_t kPlanes[3] = {0x1001B8, 0x1001D0, 0x1001E8}, kMaps[3] = {0x105074, 0x1050B4, 0x1050F4};
    constexpr uint32_t kBlocks = 0x80000, kPieces = 0x8C000;
    constexpr int kBlockPixels = 256, kMapWide = 16;

    int BlockAt(const Board &b, uint32_t map, int x, int y) {
        const int across = x >> 8;
        return across < 0 || across >= kMapWide ? 0 : Byte(b, kMaps[map] + static_cast<uint32_t>(across * 4 + ((y >> 8) & 3)));
    }
    void PlaceColumns(Board &b) {
        b.video.columns.clear();
        b.video.viewLeft = b.video.SettledView();
        for (const uint32_t plane : kPlanes) {
            const uint32_t map = Byte(b, plane + 3);
            if (Byte(b, plane + 2) == 0 || map > 2) {
                continue;
            }
            const int first = Word(b, plane) >> 6, top = static_cast<int16_t>(Word(b, plane + 0x0E)) + 0x20;
            const int moved = ring::Moved(b, first, Word(b, plane + 4));
            ring::Add(b, first, moved, 0, [&](int column, uint16_t *words) {
                const int x = column * 16;
                bool any = false;
                for (int y = top; y < top + 256; y += 16) {
                    const int block = BlockAt(b, map, x, y);
                    any = any || block;
                    const uint32_t piece = ring::RomWord(b, kBlocks + static_cast<uint32_t>(block * 128 + ((y & 255) >> 5) * 16 + ((x & 255) >> 5) * 2));
                    const uint32_t at = kPieces + piece * 8, right = (x >> 4) & 1, below = (y >> 4) & 1;
                    const uint16_t attributes = ring::RomWord(b, at + 2), corner = ring::RomWord(b, at + 4 + below * 2);
                    // (a bit for each corner's turning: 8 above and left, 4 above and right, 2 below and left, 1 below and right)
                    const int row = (y >> 4) & 31;
                    words[row * 2] = static_cast<uint16_t>((ring::RomWord(b, at) & 0xFF00) | (right ? corner & 0xFF : corner >> 8));
                    words[row * 2 + 1] = static_cast<uint16_t>((attributes & 0xFF00) | ((attributes >> (3 - right - below * 2)) & 1));
                }
                return any;
            });
        }
        ring::Sort(b);
    }
    bool Scenery(Board &b) {
        b.video.beforeScene = [](void *board) { PlaceColumns(*static_cast<Board *>(board)); };
        b.video.beforeSceneOf = &b;
        return true;
    }

    // A coin, Start, and A through How to play; score attack is player 1's from Start
    int UnseenTo(Board &b, int stage) {
        if (b.frame >= 6000 || (stage < 0 ? InGame(b) : CurrentStage(b) >= 0)) {
            return -1;
        }
        if (b.frame < kBooted) {
            return 0;
        }
        const uint64_t t = (b.frame - kBooted) % 40;
        if (!InGame(b)) {
            return t < 4 ? kUnseenCoin : t >= 16 && t < 20 ? kUnseenStart : 0;
        }
        return t % 20 < 4 ? static_cast<int>(kInButton1) : 0;
    }

    beat::Facts Facts() {
        beat::Facts f;
        f.stages = {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kBeginStagePc, "begin stage", BeginStage);
            }
        };
        f.stage = CurrentStage;
        f.canStart = [](const Board &b) { return b.frame >= 320; };
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.infiniteHealth = InfiniteHealth;
        f.infiniteLives = InfiniteLives;
        f.score = [](const Board &b) { return InGame(b) ? FromBcd(Long(b, kScore)) : 0; };
        f.scenery = Scenery;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = beat::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x58B2, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
