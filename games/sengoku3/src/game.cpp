// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Sengoku 3 (2001, Noise Factory / SNK): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (68000 A5 = 0x108000; found from RAM diffs and the game's 68000 code):
//   0x10010E + i * 0x32 : active task table (word +0x00 = type):
//       0x0600 (P1), 0x0601 (P2): word +0x12 = health (max 0x60), word +0x16 = lives
//       0x0500 (stage timer)    : word +0x16 = seconds left (starts at 0x3C = 60)
//   0x108384..0x108386  : stages 0..2 (China, Italy, Japan) chosen/cleared flags
//   0x10838C            : 0xFF while a stage is under way, 0x00 at title / select screens
//   0x1083E0 / 0x1083FE : P1 / P2 lives (words)
//   0x1083E6 / 0x108404 : P1 / P2 score (32-bit BCD)
//   0x108411..0x108413  : stages 0..2 mirror flags
//   0x108414            : current area ID (written at 0x00B0BA from the 6-byte stage table at 0x00B0C0:
//                         China 0x00, Italy 0x04, Japan 0x08, Brazil 0x0D, USA 0x13, Kyoto 0x17)
//   0x108456            : stage timer copy (word, low byte = seconds)
//   0x10FDB6 / 0x10FDB7 : MVS BIOS player 1 / player 2 active flags (1 in game, 0 at title / game over)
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
    using beat::SetWord;
    using beat::Word;

    constexpr uint32_t kTaskBase = 0x10010E;
    constexpr uint32_t kTaskStride = 0x32;
    constexpr int kTaskSlots = 24;
    constexpr uint16_t kTaskP1 = 0x0600, kTaskP2 = 0x0601, kTaskTimer = 0x0500;
    constexpr uint16_t kHealthFull = 0x60;
    constexpr uint16_t kTimeFull = 0x3C;

    constexpr uint32_t kStageFlags = 0x108384; // 3 bytes: China, Italy, Japan
    constexpr uint32_t kInStage = 0x10838C;    // 0xFF during stage play
    constexpr uint32_t kP1Lives = 0x1083E0;
    constexpr uint32_t kP1Score = 0x1083E6;
    constexpr uint32_t kP2Lives = 0x1083FE;
    constexpr uint32_t kStageMirror = 0x108411; // 3 bytes
    constexpr uint32_t kAreaId = 0x108414;
    constexpr uint32_t kTimerGlobal = 0x108456;
    constexpr uint32_t kBiosP1Active = 0x10FDB6;
    constexpr uint32_t kBiosP2Active = 0x10FDB7;

    // 0x00B0B2: maps stage index d0 (0..5) through the table at 0x00B0C0 into 0x108414 (kAreaId)
    constexpr uint32_t kStageLookupPc = 0x00B0B2;

    bool InGame(const Board &b) {
        return b.frame >= 300 && (Byte(b, kBiosP1Active) != 0 || Byte(b, kBiosP2Active) != 0);
    }

    bool InStage(const Board &b) {
        return InGame(b) && Byte(b, kInStage) == 0xFF;
    }

    int CurrentStage(const Board &b) {
        if (!InStage(b)) {
            return -1;
        }
        const uint8_t area = Byte(b, kAreaId);
        if (area < 0x04) {
            return 0;
        }
        if (area < 0x08) {
            return 1;
        }
        if (area < 0x0D) {
            return 2;
        }
        if (area < 0x13) {
            return 3;
        }
        if (area < 0x17) {
            return 4;
        }
        return 5;
    }

    bool StageSelectHook(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = beat::TargetStage(b);
        if (want < 0 || want >= 6) {
            return false;
        }
        // Only override the first stage of a new game (before any stage has started)
        if (Byte(b, kInStage) == 0xFF) {
            return false;
        }
        const int cleared = (Byte(b, kStageFlags) ? 1 : 0) + (Byte(b, kStageFlags + 1) ? 1 : 0) + (Byte(b, kStageFlags + 2) ? 1 : 0);
        if (cleared > 1) {
            return false;
        }
        c.d[0] = (c.d[0] & ~0xFFu) | static_cast<uint32_t>(want);
        if (want >= 3) {
            // Mark the three opening stages cleared so Brazil -> USA -> Kyoto progresses linearly
            for (uint32_t i = 0; i < 3; i++) {
                SetByte(b, kStageFlags + i, 1);
                SetByte(b, kStageMirror + i, 1);
            }
        } else {
            for (uint32_t i = 0; i < 3; i++) {
                const uint8_t v = (static_cast<int>(i) == want) ? 1 : 0;
                SetByte(b, kStageFlags + i, v);
                SetByte(b, kStageMirror + i, v);
            }
        }
        return false;
    }

    void InfiniteHealth(Board &b) {
        if (!InStage(b)) {
            return;
        }
        for (int i = 0; i < kTaskSlots; i++) {
            const uint32_t slot = kTaskBase + static_cast<uint32_t>(i) * kTaskStride;
            const uint16_t type = Word(b, slot);
            if (type == kTaskP1 || type == kTaskP2) {
                const uint16_t hp = Word(b, slot + 0x12);
                if (hp > 0 && hp < kHealthFull) {
                    SetWord(b, slot + 0x12, kHealthFull);
                }
            }
        }
    }

    void InfiniteLives(Board &b) {
        if (!InStage(b)) {
            return;
        }
        for (int i = 0; i < kTaskSlots; i++) {
            const uint32_t slot = kTaskBase + static_cast<uint32_t>(i) * kTaskStride;
            const uint16_t type = Word(b, slot);
            if (type == kTaskP1 || type == kTaskP2) {
                if (Word(b, slot + 0x16) < 2) {
                    SetWord(b, slot + 0x16, 2);
                }
            }
        }
        if (Byte(b, kBiosP1Active) && Word(b, kP1Lives) < 2) {
            SetWord(b, kP1Lives, 2);
        }
        if (Byte(b, kBiosP2Active) && Word(b, kP2Lives) < 2) {
            SetWord(b, kP2Lives, 2);
        }
    }

    void InfiniteTime(Board &b) {
        if (!InStage(b)) {
            return;
        }
        for (int i = 0; i < kTaskSlots; i++) {
            const uint32_t slot = kTaskBase + static_cast<uint32_t>(i) * kTaskStride;
            if (Word(b, slot) == kTaskTimer) {
                const uint16_t t = Word(b, slot + 0x16);
                if (t > 0 && t < kTimeFull) {
                    SetWord(b, slot + 0x16, kTimeFull);
                }
            }
        }
        const uint16_t gt = Word(b, kTimerGlobal);
        if (gt > 0 && gt < kTimeFull) {
            SetWord(b, kTimerGlobal, kTimeFull);
        }
    }

    // Widescreen: the scenery is objects drawn by 003DA8, each with +A6 (u16) how many maps and from +A8 for each its address
    // (u32) and where it is (u16 across, u16 down). A map is its columns and rows (u16) and two words a tile, a column after the
    // other; the game makes a chain of up to 21 sprites of the part in the board's picture anew every frame
    constexpr uint32_t kObjects = 0x1000B0, kObjectsEnd = 0x10F000, kObjectBytes = 0xFA, kDrawnBy = 0x38, kDrawsMaps = 0x003DA8;
    constexpr uint32_t kMapCount = 0xA6, kMaps = 0xA8, kCameraX = 0x1084BC, kCameraY = 0x1084C0;
    constexpr int kChain = 21;
    void AddMap(Board &b, uint32_t entry) {
        const uint16_t *vram = b.video.s.vram;
        const uint32_t map = ring::At(Long(b, entry));
        const int across = ring::RomWord(b, map), down = ring::RomWord(b, map + 2);
        const int x = static_cast<int16_t>(Word(b, entry + 4) - Word(b, kCameraX)), y = static_cast<int16_t>(Word(b, entry + 6) - Word(b, kCameraY));
        const auto cell = [&](int column, int row) { return map + 4 + static_cast<uint32_t>(column * down + row) * 4; };
        // The chain it has now is known by its first column's tiles, near where that would be (the work RAM may be a frame
        // ahead of it, so a column or a row to either side too)
        for (int first = 1; first <= 381 - kChain; first++) {
            const uint16_t tall = vram[0x8200 + first];
            const int rows = tall & 63;
            if ((tall & 64) || rows == 0 || rows > 16) {
                continue;
            }
            const int left = (((vram[0x8400 + first] >> 7) + 96) & 511) - 96, top = (((0x1F0 - (tall >> 7)) + 256) & 511) - 256;
            const int column = (left - x + 8) >> 4, row = (top - y + 8) >> 4;
            if (std::abs(x + column * 16 - left) > 8 || std::abs(y + row * 16 - top) > 8 || column < 0 || row < 0 || column >= across || row + rows > down) {
                continue;
            }
            bool same = true;
            for (int i = 0; i < rows * 2 && same; i++) {
                same = vram[first * 64 + i] == ring::RomWord(b, cell(column, row) + static_cast<uint32_t>(i) * 2);
            }
            if (!same) {
                continue;
            }
            int count = 1;
            while (count < kChain && (vram[0x8200 + first + count] & 64)) {
                count++;
            }
            for (int at = 0; at < across; at++) {
                const int there = left + (at - column) * 16;
                if ((at >= column && at < column + count) || there <= -112 || there >= 416) {
                    continue;
                }
                NeoVideo::StageColumn made{};
                made.sprite = first;
                made.x = there;
                made.y = (0x200 - (tall >> 7)) & 511;
                made.rows = rows;
                for (int i = 0; i < rows * 2; i++) {
                    made.words[i] = ring::RomWord(b, cell(at, row) + static_cast<uint32_t>(i) * 2);
                }
                b.video.columns.push_back(made);
            }
            return;
        }
    }
    void PlaceColumns(Board &b) {
        b.video.columns.clear();
        b.video.viewLeft = b.video.SettledView();
        for (uint32_t object = kObjects; object < kObjectsEnd; object += kObjectBytes) {
            const uint32_t count = Long(b, object + kDrawnBy) == kDrawsMaps ? Word(b, object + kMapCount) : 0;
            for (uint32_t i = 0; i < count && i < 8; i++) {
                AddMap(b, object + kMaps + i * 8);
            }
        }
        ring::Sort(b);
    }
    bool Scenery(Board &b) {
        b.video.beforeScene = [](void *board) { PlaceColumns(*static_cast<Board *>(board)); };
        b.video.beforeSceneOf = &b;
        return true;
    }

    int UnseenTo(Board &b, int stage) {
        if (b.frame >= 3000) {
            return -1;
        }
        if (stage < 0) {
            // Score attack: insert 1 credit, press Start, hand control to player 1 at player select
            if (b.frame >= 420 && Byte(b, kBiosP1Active) != 0) {
                return -1;
            }
            if (b.frame >= 340 && b.frame < 344) {
                return kUnseenCoin;
            }
            if (b.frame >= 370 && b.frame < 374) {
                return kUnseenStart;
            }
            return 0;
        }
        // Begin at the stage: coin + Start, then tap A to pass How to play, Player select and Stage select
        if (InStage(b)) {
            return -1;
        }
        if (b.frame >= 340 && b.frame < 344) {
            return kUnseenCoin;
        }
        if (b.frame >= 370 && b.frame < 374) {
            return kUnseenStart;
        }
        if (b.frame >= 650 && ((b.frame - 650) % 45) < 4) {
            return static_cast<int>(kInButton1);
        }
        return 0;
    }

    beat::Facts Facts() {
        beat::Facts f;
        f.stages = {"China", "Italy", "Japan", "Brazil", "USA", "Kyoto"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kStageLookupPc, "stage select", StageSelectHook);
            }
        };
        f.stage = CurrentStage;
        f.canStart = [](const Board &b) { return b.frame >= 320; };
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.infiniteHealth = InfiniteHealth;
        f.infiniteLives = InfiniteLives;
        f.infiniteTime = InfiniteTime;
        f.score = [](const Board &b) { return InStage(b) ? FromBcd(Long(b, kP1Score)) : 0u; };
        f.scenery = Scenery;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = beat::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x3038, 0x20, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x15 | 1u << 0x16 | 1u << 0x17 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C | 1u << 0x1D | 1u << 0x1E;
        g.soundtrack.twoParamCmds = 1u << 0x14; // (a bank's command and its voice, both)
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
