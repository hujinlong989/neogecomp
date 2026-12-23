// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Sengoku 2 (1993, SNK): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (68000 A5 = 0x108000; found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x100090 (u32)       : the routine that runs the game now: 008680 while a stage is played, 008B58 to begin the next
//   0x100190 (u16)       : bit 15 = a game, not the demo
//   0x1001AE, 0x1001B0 (u16) : players 1's and 2's lives, this one too
//   0x1001B2, 0x1001B6 (u32) : ... and their scores, BCD
//   0x1001F6 (u16)       : the stage
//   0x102C6C, 0x102D6C   : the two players: +86 (u16) health, 6 when full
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

    constexpr uint32_t kRoutine = 0x100090, kPlayRoutine = 0x008680;
    constexpr uint32_t kGame = 0x100190, kLives = 0x1001AE, kScore = 0x1001B2, kStage = 0x1001F6;
    constexpr uint32_t kPlayers[2] = {0x102C6C, 0x102D6C}, kHealth = 0x86;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint16_t kHealthFull = 6;
    constexpr uint64_t kBooted = 300;
    constexpr int kStages = 4; // (after them the ending, 4 and 5, the demo's, 6 and 7, and one more no game reaches)

    constexpr uint32_t kNextStagePc = 0x008B58; // a stage about to begin, the word at kStage its number

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 && (Word(b, kGame) & 0x8000) != 0 &&
               (Byte(b, kBiosPlayers) != 0 || Byte(b, kBiosPlayers + 1) != 0);
    }
    int CurrentStage(const Board &b) {
        const int stage = Word(b, kStage);
        return InGame(b) && Long(b, kRoutine) == kPlayRoutine && stage < kStages ? stage : -1;
    }

    // The first stage of a new game: the one chosen (0 is only ever the first's number)
    bool NextStage(M68K &c) {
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
            if (CurrentStage(b) >= 0 && Byte(b, kBiosPlayers + side) == 1 && Word(b, kLives + side * 2) < 3) {
                SetWord(b, kLives + side * 2, 3);
            }
        }
    }

    // Widescreen: the planes' columns past the board's edges, from the maps as 0047D6-0048AA and 0049C0 read them. A plane's
    // block: +50, +54 (u16) where the picture is in it, +70 (u16) where its first sprite's tiles are in video memory, +73
    // (u8) bit 7 = its columns come from the map at +74 (u32), +78 (u8) how many blocks across, gone round, +79 (u8) how many
    // down, +7E (u16) the row of tiles above the first in video memory. A block is 20 tiles by 16
    constexpr uint32_t kPlanes[2] = {0x10AE6C, 0x10AF6C};
    constexpr uint32_t kBlocks = 0x56A30, kPalettes = 0x40582;
    constexpr int kBlockColumns = 20;
    void PlaceColumns(Board &b) {
        b.video.columns.clear();
        b.video.viewLeft = b.video.SettledView();
        for (const uint32_t plane : kPlanes) {
            const int first = Word(b, plane + 0x70) >> 6, across = Byte(b, plane + 0x78), down = Byte(b, plane + 0x79);
            const uint32_t map = Long(b, plane + 0x74);
            if (!(Byte(b, plane + 0x73) & 0x80) || across == 0 || first == 0 || first > 349) {
                continue;
            }
            const int top = static_cast<int16_t>(Word(b, plane + 0x7E)) + 16;
            ring::Add(b, first, ring::Moved(b, first, Word(b, plane + 0x50)), 0, [&](int column, uint16_t *words) {
                if (column < 0) {
                    return false;
                }
                for (int y = top; y < top + 256; y += 16) {
                    const uint32_t at = map + static_cast<uint32_t>((column / kBlockColumns) % across * down + ((y >> 8) & 0xFF));
                    const uint32_t block = at < b.program.size() ? b.program[at] : 0;
                    const uint16_t word = ring::RomWord(b, kBlocks + block * 640 + static_cast<uint32_t>(column % kBlockColumns * 32 + ((y >> 4) & 15) * 2));
                    const int row = (y >> 4) & 31;
                    if (word & 0x3FFF) {
                        words[row * 2] = static_cast<uint16_t>((word & 0x3FFF) + 0x8000);
                        words[row * 2 + 1] = static_cast<uint16_t>(b.program[kPalettes + (word & 0x3FFF)] << 8 | word >> 14);
                    }
                }
                return true;
            });
        }
        ring::Sort(b);
    }
    bool Scenery(Board &b) {
        // (the bosses' places, and those between, are one block, as wide as the board's picture)
        if (Byte(b, kPlanes[0] + 0x78) == 1) {
            return false;
        }
        b.video.beforeScene = [](void *board) { PlaceColumns(*static_cast<Board *>(board)); };
        b.video.beforeSceneOf = &b;
        return true;
    }

    // A coin, Start, and A through how to play and the story; score attack is player 1's from Start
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
        f.stages = {"First Area (157X)", "Second Area (194X)", "Third Area (199X)", "Fourth Area (Demon Castle)"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kNextStagePc, "next stage", NextStage);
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
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x596E, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
