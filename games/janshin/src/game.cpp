// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Jyanshin Densetsu: Quest of Jongmaster (1994, Aicom): its facts for the board and mahjong games' tools
// (runtime/sports.h): the place of the journey to start at, the health, the magic and a turn's clock.
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of scripted games):
//   0x104C52, 54, 56 (u16)   : the map (0-17 hex, table 00F6CA) and where the hero stands on it; 0x104C90-94 the same
//                              for a continue (a new game sets both: 0054FC)
//   0x104C64, 0x104C66 (u16) : the most health and magic, in decimal digits, which the level gives (table 0127D4)
//   0x104C68, 0x104C6A (u16) : the health and the magic
//   0x104C6E, 0x104C70 (u16) : the level and the experience it comes from (00D24E)
//   0x108418 (u8, u8)        : a turn's clock: its seconds, then the frames of one (03423C)
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "ngcd.h"
#include "songs.h"

namespace neogecomp {

using sports::Byte;
using sports::Long;
using sports::SetWord;
using sports::Word;

namespace {
    constexpr uint32_t kMap = 0x104C52, kMostHealth = 0x104C64, kMostMagic = 0x104C66, kHealth = 0x104C68, kMagic = 0x104C6A;
    constexpr uint32_t kExperience = 0x104C70, kContinueAt = 0x104C90, kTurnClock = 0x108418;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kDrawMapPc = 0x00F35E; // d4: the map, d5, d6: where on it
    constexpr uint32_t kLevelPc = 0x00D298;   // the level is looked up from the experience, d0 (00D24E's second half)
    constexpr uint32_t kClockPc = 0x03423C;   // a turn's clock goes on
    constexpr uint32_t kNewGameMap = 0x00551A, kNewGameLevel = 0x005546; // where a new game called the first two from
    constexpr uint32_t kSavedRegisters = 60;                               // that 00D24E puts on the stack first
    // Each place: its map, where its door leads, and the experience of a hero who has come so far
    struct Place {
        uint16_t map, x, y, experience;
    };
    constexpr Place kPlaces[] = {{0x04, 0x14, 0x38, 0x0000}, {0x02, 0x28, 0x0E, 0x009B}, {0x09, 0x3C, 0x2A, 0x056C},
                                 {0x0C, 0x14, 0x1C, 0x0BB5}, {0x0F, 0x3C, 0x54, 0x12BD}, {0x10, 0x28, 0x0E, 0x1C7C},
                                 {0x11, 0x28, 0x46, 0x274B}, {0x13, 0x28, 0x38, 0x5199}};
    constexpr int kPlaceCount = 8;
    constexpr uint8_t kShort = 9;
    constexpr uint16_t kFullTurn = 0x0C00;
    enum Aids : unsigned { kInfiniteHealth, kInfiniteMagic, kNoHurry };

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2 && Byte(b, kBiosPlayers) == 1;
    }
    bool Playing(Board &b) {
        return InGame(b) && Word(b, kMostHealth) != 0;
    }
    int CurrentPlace(const Board &b) {
        if (InGame(b) && Word(b, kMostHealth) != 0) {
            for (int i = 0; i < kPlaceCount; i++) {
                if (kPlaces[i].map == Word(b, kMap)) {
                    return i;
                }
            }
        }
        return -1;
    }

    // Start at place: a new game's first map is the chosen one, and its hero has the experience to match
    const Place *Wanted(const Board &b) {
        const int want = sports::TargetStage(b);
        return want > 0 && want < kPlaceCount ? &kPlaces[want] : nullptr;
    }
    bool DrawMap(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const Place *place = Wanted(b);
        if (place && Long(b, c.a[7]) == kNewGameMap) {
            c.d[4] = place->map;
            c.d[5] = place->x;
            c.d[6] = place->y;
            SetWord(b, kContinueAt, place->map);
            SetWord(b, kContinueAt + 2, place->x);
            SetWord(b, kContinueAt + 4, place->y);
        }
        return false;
    }
    bool Level(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const Place *place = Wanted(b);
        if (place && Long(b, c.a[7] + kSavedRegisters) == kNewGameLevel) {
            c.d[0] = place->experience;
            SetWord(b, kExperience, place->experience);
        }
        return false;
    }
    bool Clock(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const uint8_t seconds = Byte(b, kTurnClock);
        if (sports::AidOn(b, kNoHurry) && seconds > 1 && seconds < kShort) {
            SetWord(b, kTurnClock, kFullTurn);
        }
        return false;
    }

    void InfiniteHealth(Board &b) {
        if (Playing(b)) {
            SetWord(b, kHealth, Word(b, kMostHealth));
        }
    }
    void InfiniteMagic(Board &b) {
        if (Playing(b)) {
            SetWord(b, kMagic, Word(b, kMostMagic));
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        f.stages = {"Place 1", "Place 2", "Place 3", "Place 4", "Place 5", "Place 6", "Place 7", "Place 8"};
        f.stageLabel = "Start at place";
        f.stageHelp = "A new game begins its journey at the place chosen, with the level to match (Off: as the board).";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kDrawMapPc, "drawmap", DrawMap);
                AddHook(kLevelPc, "level", Level);
                AddHook(kClockPc, "clock", Clock);
            }
        };
        f.stage = CurrentPlace;
        f.playing = Playing;
        f.aids = {{"infinite_health", "Infinite health", "Your health (HP) never runs out.", InfiniteHealth},
                  {"infinite_magic", "Infinite magic", "Your magic (MP) never runs out.", InfiniteMagic},
                  {"no_hurry", "Take your time", "The clock of a turn never runs out.", nullptr}};
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0xF2E4, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
