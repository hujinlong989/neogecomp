// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Eight Man (1991, Pallas and SNK): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x10047B (u8)      : which area is played, 0-14 (0F the ending; 10 and 11 the pictures between). The table at 0503AC has
//                        each one's stage and area in it
//   0x100481 (u8)      : 1 = being played
//   0x100482, 0x100483 : the clock: BCD, and the frames left of this count
//   0x100C00, 0x101100 : the players: +62 (u8) 1 = playing; +F0 (u32) score, BCD; +F5 (u8) bombs; +F6 (u8) health, of 3, up to
//                        5; +F7 (u8) lives, this one too
#include "../../../runtime/beat.h"
#include "../../../runtime/native68k.h"
#include "../../../runtime/ring.h"
#include "songs.h"

namespace neogecomp {

namespace {
    using beat::Byte;
    using beat::FromBcd;
    using beat::Long;
    using beat::SetByte;
    using beat::Word;

    constexpr uint32_t kArea = 0x10047B, kPlaying = 0x100481, kClockFrames = 0x100483, kPlayers[2] = {0x100C00, 0x101100};
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint64_t kBooted = 300;
    constexpr int kAreas = 15;
    constexpr uint8_t kHealthFull = 3, kLivesFull = 3;

    constexpr uint32_t kStep = 0x10047A;       // which step of the game: its table (001440) has each area's in turn
    constexpr uint32_t kBeginPc = 0x00585C;    // a new game goes on to its first area's step
    constexpr uint32_t kGoOnPc = 0x005860;     // a game goes on with the area and the step set
    constexpr uint32_t kStepOfArea = 0x00584C; // each area's step, for a game continued from a memory card

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int CurrentStage(const Board &b) {
        return InGame(b) && Byte(b, kPlaying) == 1 && Byte(b, kArea) < kAreas ? Byte(b, kArea) : -1;
    }

    // The first area of a new game: the one chosen, as a memory card's is
    bool Begin(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int area = beat::TargetStage(b);
        if (area <= 0 || area >= kAreas || !InGame(b)) {
            return false;
        }
        SetByte(b, kArea, static_cast<uint8_t>(area));
        SetByte(b, kStep, b.program[kStepOfArea + static_cast<uint32_t>(area)]);
        c.pc = kGoOnPc;
        return true;
    }

    void InfiniteHealth(Board &b) {
        for (const uint32_t player : kPlayers) {
            const uint8_t health = Byte(b, player + 0xF6);
            if (CurrentStage(b) >= 0 && health > 0 && health < kHealthFull) {
                SetByte(b, player + 0xF6, kHealthFull);
            }
        }
    }
    void InfiniteLives(Board &b) {
        for (const uint32_t player : kPlayers) {
            const uint8_t lives = Byte(b, player + 0xF7);
            if (CurrentStage(b) >= 0 && lives > 0 && lives < kLivesFull) {
                SetByte(b, player + 0xF7, kLivesFull);
            }
        }
    }
    void InfiniteTime(Board &b) {
        if (CurrentStage(b) >= 0) {
            SetByte(b, kClockFrames, 0x80);
        }
    }

    // Widescreen: the planes' columns past the board's edges, from the maps as 002902-002A08 read them. A plane's block:
    // +0 (u32) a table with two longs for each 256 pixels down (the map there and the one below it), +4, +6 (u16) where
    // the picture is in it, +0C (u16) the sprite before its first. A map has a byte a block, 16 tiles by 16
    constexpr uint32_t kPlanes[2] = {0x103000, 0x103040}, kMapRound = 0x10047F; // (kMapRound (u8): not 0 = 16 blocks, gone round)
    constexpr uint32_t kBlocks = 0x22000, kPalettes = 0x18000, kFlips = 0x2A12;
    void PlaceColumns(Board &b) {
        b.video.columns.clear();
        b.video.viewLeft = b.video.SettledView(120); // (its night sky is the backdrop, black)
        for (const uint32_t plane : kPlanes) {
            const uint32_t y = Word(b, plane + 6), maps = Long(b, plane) + (y >> 8) * 4;
            const int first = Word(b, plane + 0x0C) + 1;
            if (Byte(b, plane + 0x20) == 0 || first > 349) {
                continue;
            }
            ring::Add(b, first, ring::Moved(b, first, Word(b, plane + 4)), 0, [&](int column, uint16_t *words) {
                if (Byte(b, kMapRound)) {
                    column &= 0xFF;
                }
                if (column < 0) {
                    return false;
                }
                const uint32_t top = (y >> 4) & 31;
                for (uint32_t row = top; row < top + 16; row++) {
                    const uint32_t map = ring::RomLong(b, maps + ((row ^ top) & 16 ? 4 : 0)) + static_cast<uint32_t>(column >> 4);
                    const uint32_t block = map < b.program.size() ? b.program[map] : 0;
                    const uint16_t word = ring::RomWord(b, kBlocks + ((block * 512 + static_cast<uint32_t>(column & 15) * 32 + (row & 15) * 2) & 0xFFFF));
                    words[(row & 31) * 2] = word & 0x3FFF;
                    words[(row & 31) * 2 + 1] = static_cast<uint16_t>(b.program[kPalettes + (word & 0x3FFF)] << 8 | b.program[kFlips + (word >> 14)]);
                }
                return true;
            });
        }
        ring::Sort(b);
    }
    bool Scenery(Board &b) {
        b.video.beforeScene = [](void *board) { PlaceColumns(*static_cast<Board *>(board)); };
        b.video.beforeSceneOf = &b;
        return true;
    }

    // A coin, Start, and Start through the opening and How to play; score attack is player 1's from Start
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
        constexpr int kAreasOf[4] = {3, 2, 4, 6};
        for (int stage = 0; stage < 4; stage++) {
            for (int area = 1; area <= kAreasOf[stage]; area++) {
                f.stages.push_back("Stage " + std::to_string(stage + 1) + ", area " + std::to_string(area));
            }
        }
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kBeginPc, "begin game", Begin);
            }
        };
        f.stage = CurrentStage;
        f.canStart = [](const Board &b) { return b.frame >= 320; };
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.infiniteHealth = InfiniteHealth;
        f.infiniteLives = InfiniteLives;
        f.infiniteTime = InfiniteTime;
        f.score = [](const Board &b) { return InGame(b) ? FromBcd(Long(b, kPlayers[0] + 0xF0)) : 0; };
        f.scenery = Scenery;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = beat::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x4C4C, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
