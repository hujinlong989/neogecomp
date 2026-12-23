// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Mutation Nation (1992, SNK): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x101000 (u16)       : what the game does now (an offset into the table of routines at 0028EC): 10 begins a scene,
//                          14 plays it
//   0x101060 (u16)       : the scene. Areas are several scenes each; the memory card's table of the ones they begin at is
//                          at 0021B2. 13 is How to play, 21 the opening
//   0x101562 (u8)        : a boss's clock: seconds from 99, 0 without one
//   0x1000C2 (u32)       : player 1's score, BCD
//   0x102000, 0x102100   : the two players: +18 (u16) health, 40 when full. There are no lives: a player falls and continues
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

    constexpr uint32_t kMode = 0x101000, kScene = 0x101060, kScore = 0x1000C2, kClock = 0x101562;
    constexpr uint32_t kPlayers[2] = {0x102000, 0x102100}, kHealth = 0x18;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint16_t kHealthFull = 0x40, kPlays = 0x14;
    constexpr uint8_t kClockFull = 99;
    constexpr uint64_t kBooted = 300;
    // The scene each area begins at, and the one after the last
    constexpr uint16_t kAreas[] = {0x00, 0x04, 0x08, 0x0C, 0x10, 0x14, 0x1D};
    constexpr int kStages = 6;

    constexpr uint32_t kBeginScenePc = 0x0041EE; // the routine that begins the scene whose number is at kScene

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int CurrentStage(const Board &b) {
        const uint16_t scene = Word(b, kScene);
        if (InGame(b) && Word(b, kMode) == kPlays && scene != 0x13) {
            for (int i = 0; i < kStages; i++) {
                if (scene >= kAreas[i] && scene < kAreas[i + 1]) {
                    return i;
                }
            }
        }
        return -1;
    }

    // The first scene of a new game: the chosen area's (0 is only ever the first's number)
    bool BeginScene(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = beat::TargetStage(b);
        if (stage > 0 && stage < kStages && InGame(b) && Word(b, kScene) == 0) {
            SetWord(b, kScene, kAreas[stage]);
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

    void InfiniteTime(Board &b) {
        if (CurrentStage(b) >= 0 && Byte(b, kClock) > 0 && Byte(b, kClock) < kClockFull) {
            beat::SetByte(b, kClock, kClockFull);
        }
    }

    // Widescreen: the planes' columns past the board's edges, from the maps as 00A5DC-00A7B4 read them. A plane's block:
    // +0 (u32) how far across it is, in 128ths of a pixel, +18 (u16) the sprite before its first, +1C (u32) its map, two bytes
    // (a block above and one below, 16 tiles by 16) every 256 pixels, +25 (u8) how many of them, gone round (0: no map)
    constexpr uint32_t kPlanes[3] = {0x102C40, 0x102C80, 0x102CC0}, kTileSet = 0x10105A;
    struct Tiles {
        uint32_t blocks, palettes, sets;
    };
    constexpr Tiles kTiles[8] = {{0x357BA, 0x389BA, 0x3963A}, {0x3E0EA, 0x410EA, 0x41CEA}, {0x39E8A, 0x3CE8A, 0x3DA8A},
                                 {0x424BA, 0x45ABA, 0x4683A}, {0x47022, 0x49222, 0x49AA2}, {0x49F8A, 0x4CD8A, 0x4D90A},
                                 {0x4EDEE, 0x4FDEE, 0x501EE}, {0x4E00A, 0x4EA0A, 0x4EC8A}};
    constexpr uint32_t kFlips = 0xA7B6; // (4 bytes: a tile's top two bits as its attributes have them)

    void PlaceColumns(Board &b) {
        b.video.columns.clear();
        b.video.viewLeft = b.video.SettledView(16);
        const Tiles &set = kTiles[Word(b, kTileSet) & 7];
        for (const uint32_t plane : kPlanes) {
            const uint32_t map = Long(b, plane + 0x1C);
            const int first = Word(b, plane + 0x18) + 1, pages = Byte(b, plane + 0x25);
            if (map == 0 || first > 349) {
                continue;
            }
            const int moved = ring::Moved(b, first, static_cast<int32_t>(Long(b, plane)) >> 7);
            ring::Add(b, first, moved, 0, [&](int column, uint16_t *words) {
                if (pages == 0) { // (all its columns are there from the scene's beginning, and go round)
                    std::copy_n(&b.video.s.vram[(first + (column & 31)) * 64], 64, words);
                    return true;
                }
                if (column < 0) {
                    return false;
                }
                const uint16_t blocks = ring::RomWord(b, map + static_cast<uint32_t>((column >> 4) & (pages - 1)) * 2);
                for (int row = 0; row < 32; row++) {
                    const uint32_t block = row < 16 ? blocks >> 8 : blocks & 0xFF, at = static_cast<uint32_t>((column & 15) * 32 + (row & 15) * 2);
                    const uint16_t tile = ring::RomWord(b, set.blocks + block * 512 + at);
                    const uint32_t palettes = set.sets + ring::RomWord(b, set.palettes + block * 128 + static_cast<uint32_t>((column & 15) * 8 + ((row & 15) >> 2) * 2)) * 4u;
                    words[row * 2] = tile & 0x3FFF;
                    words[row * 2 + 1] = static_cast<uint16_t>(b.program[(palettes + (row & 3)) & 0xFFFFF] << 8 | b.program[kFlips + (tile >> 14)]);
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
        f.stages = {"Area 1", "Area 2", "Area 3", "Area 4", "Area 5", "Area 6"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kBeginScenePc, "begin scene", BeginScene);
            }
        };
        f.stage = CurrentStage;
        f.canStart = [](const Board &b) { return b.frame >= 320; };
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.infiniteHealth = InfiniteHealth;
        f.infiniteTime = InfiniteTime;
        f.score = [](const Board &b) { return InGame(b) ? FromBcd(Long(b, kScore)) : 0; };
        f.scenery = Scenery;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = beat::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0xD697, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
