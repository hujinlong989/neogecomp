// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Golden Axe Neo Geo (2025, h0ffman's port of Sega's game of 1989): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x103184 (u8)       : the stage, 0 to 4, and 5 for what comes after them
//   0x103060 (u8)       : bit 0 = the title or the demo, no player's game; bit 6 = the first stage's opening scene
//   0x103062, 0x103063 (u8) : the two players, bit 0 = in the game
//   0x102452, 0x1024D2 (u8) : ... their lives, this one too
//   0x1004AA, 0x1006AA (u8) : ... and their health, 0x30 when full (three bars of 0x10)
//   0x102474 + 2 * stage (u8) : player 1's points of each stage; the game's last screen makes the total score of them
//                         (0268C2): each times its stage's number, times 5
//   0x10043A + 0x80 * n : everybody and everything: player 1 the first, player 2 the fifth, the others from the ninth.
//                         +0 (u8) bit 7 = there; +10 across, +14 into the picture, +18 up (s16, 0x1000 the scenery's 0)
//   0x1000C6, 0x1000E2  : the two planes of scenery (0011A0): +2 the first of its sprites, +4 (u32) its map, +8 how
//                         many columns, +0A how many tiles in one, +0E where the picture is in it, +10 which is leftmost
#include "../../../runtime/beat.h"
#include "../../../runtime/native68k.h"
#include "../../../runtime/ring.h"
#include "songs.h"

#include <algorithm>
#include <vector>

namespace neogecomp {

namespace {
    using beat::Byte;
    using beat::Long;
    using beat::SetByte;
    using beat::Word;

    constexpr uint32_t kStage = 0x103184, kDemo = 0x103060, kPlaying = 0x103062;
    constexpr uint32_t kLives[2] = {0x102452, 0x1024D2}, kHealth[2] = {0x1004AA, 0x1006AA};
    constexpr uint32_t kPoints = 0x102474;
    constexpr uint32_t kBiosMode = 0x10FDAF;
    constexpr uint32_t kPlanes[2] = {0x1000C6, 0x1000E2};
    constexpr uint8_t kHealthFull = 0x30;
    constexpr uint64_t kBooted = 300;
    constexpr int kStages = 5;

    constexpr uint32_t kStagePc = 0x002D74; // a stage about to be set up, the byte at kStage its number

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 && (Byte(b, kDemo) & 1) == 0 &&
               ((Byte(b, kPlaying) | Byte(b, kPlaying + 1)) & 1) != 0;
    }
    // (the stage's far scenery is only there once the stage has begun, and stays while a player who fell comes back)
    int CurrentStage(const Board &b) {
        const int stage = Byte(b, kStage);
        return InGame(b) && stage < kStages && Word(b, kPlanes[0]) != 0 ? stage : -1;
    }

    // The first stage of a new game: the one chosen (0 is only ever the first's number)
    bool StageBegins(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = beat::TargetStage(b);
        if (stage > 0 && stage < kStages && InGame(b) && Byte(b, kStage) == 0) {
            SetByte(b, kStage, static_cast<uint8_t>(stage));
        }
        return false;
    }

    void InfiniteHealth(Board &b) {
        for (const uint32_t health : kHealth) {
            const uint8_t now = Byte(b, health);
            if (CurrentStage(b) >= 0 && now > 0 && now < kHealthFull) {
                SetByte(b, health, kHealthFull);
            }
        }
    }
    void InfiniteLives(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            const uint8_t lives = Byte(b, kLives[side]);
            if (CurrentStage(b) >= 0 && (Byte(b, kPlaying + side) & 1) && lives > 0 && lives < 3) {
                SetByte(b, kLives[side], 3);
            }
        }
    }

    // The total score of the game's last screen, as it would be now
    uint32_t Score(const Board &b) {
        uint32_t total = 0;
        for (uint32_t stage = 0; stage < kStages; stage++) {
            total += Byte(b, kPoints + stage * 2) * (stage + 1) * 5;
        }
        return InGame(b) ? total : 0;
    }

    // Hit boxes, as 005B26 tests them: an attack's (4 bytes before its animation, made whole by 005972 in D4 to D7) against
    // everybody's own (+68 to +6E: left, right, top, bottom). One of no width, or with bit 7 of +7B set, cannot be hit
    constexpr uint32_t kObjects = 0x10043A, kObjectSize = 0x80;
    constexpr uint32_t kObjectCount = 40;
    constexpr uint32_t kPlayerHitsPc = 0x005A5E, kEnemyHitsPc = 0x005AF2;

    int Signed(const Board &b, uint32_t address) {
        return static_cast<int16_t>(Word(b, address));
    }
    // Where the picture has a place of the scenery (007F64, 007E54): the further into the picture, the lower it is seen
    int Across(const Board &b, int x) {
        return static_cast<int16_t>(x - 0x1000 + Word(b, 0x103132) + Word(b, 0x10315A) + 0xC0 - 0xB8);
    }
    int Down(const Board &b, uint32_t object, int up) {
        const int into = Signed(b, object + 0x14) - 0x1000;
        return static_cast<int16_t>(into - (into >> 2) + up - 0x1000 + Word(b, 0x103134) - Word(b, 0x103162));
    }
    HitBox BoxAt(const Board &b, uint32_t object, int left, int right, int top, int bottom, HitBox::Kind kind) {
        HitBox out{};
        out.x0 = static_cast<float>(Across(b, left)), out.x1 = static_cast<float>(Across(b, right));
        out.y0 = static_cast<float>(Down(b, object, top)), out.y1 = static_cast<float>(Down(b, object, bottom));
        out.kind = kind;
        return out;
    }
    bool Hits(M68K &c) {
        const Board &b = static_cast<const Board &>(c.bus);
        const auto at = [&](int n) { return static_cast<int>(static_cast<int16_t>(c.d[n])); };
        beat::Strike(b, c.a[6], BoxAt(b, c.a[6], at(4), at(5), at(6), at(7), HitBox::Attack));
        return false;
    }
    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (CurrentStage(b) < 0) {
            return;
        }
        for (uint32_t i = 0; i < kObjectCount; i++) {
            const uint32_t object = kObjects + i * kObjectSize;
            if (!(Byte(b, object) & 0x80) || (Byte(b, object + 0x7B) & 0x80) || Word(b, object + 0x68) == 0) {
                continue;
            }
            const HitBox one = BoxAt(b, object, Signed(b, object + 0x68), Signed(b, object + 0x6A), Signed(b, object + 0x6C),
                                     Signed(b, object + 0x6E), HitBox::Hurt);
            if (one.x1 > one.x0 && one.y1 > one.y0) {
                out.push_back(one);
            }
        }
        beat::AddStrikes(b, out);
    }

    // Widescreen: the planes' columns past the board's edges, from the same maps (0011F4: a column's tiles from the top, two
    // words each)
    constexpr int kShown = 21; // (columns the board shows, a sprite each)
    constexpr int kEagle = 3; // (the stage whose far scenery goes round: past the map's end, the 32 columns before it again)

    // Those the game leaves out as past the board's picture: made as 000758 makes the others. The game works out where each
    // would be drawn before it asks whether to (007F88, 008122), and draws what it has once all are done (001906), in the
    // blanking after (00099A). The picture only: made again by every frame, not the board's state
    constexpr uint32_t kPlacedPc = 0x007F88, kPlacedOtherPc = 0x008122, kListedPc = 0x001906, kDrawnPc = 0x00099A;
    constexpr uint32_t kPictures = 0x05DA24, kPicturesTurned = 0x067A14, kPictureCount = 0x499;
    struct Outside {
        int order; // (which are drawn over which)
        int x, y;
        uint32_t picture;
        uint16_t attributes;
        bool turned, front;
    };
    struct Cast {
        std::vector<Outside> outside;
        bool any = false; // (whether the game placed anybody at all: it does not while it stands still)
    } g_placing, g_listed, g_drawn;

    void Placed(const M68K &c, int plane) {
        const Board &b = static_cast<const Board &>(c.bus);
        const uint32_t object = c.a[6];
        const auto left = static_cast<uint16_t>(c.d[2]), right = static_cast<uint16_t>(c.d[4] + c.d[7]);
        const auto top = static_cast<int16_t>(c.d[1]), bottom = static_cast<int16_t>(c.d[0]);
        g_placing.any = true;
        if ((left < 0x200 && right >= 0xB9) || top >= 0xE0 || bottom < 0 || (Byte(b, object + 0x0E) & 0x1F) != 0) {
            return;
        }
        const int kind = Byte(b, object + 0x0D) & 3;
        const int depth = kind == 1 && plane == 1 ? Word(b, object + 0x30) * 2 + (Byte(b, object + 0x0D) >> 7) : 0;
        g_placing.outside.push_back({(kind * 2 + plane) * 0x20000 + depth, static_cast<int16_t>(left) - 0xB8, top + 16, Word(b, object + 6),
                                     static_cast<uint16_t>((0xC0 + (Byte(b, object + 0x0A) & 0x3F)) << 8), (Byte(b, object) & 1) != 0,
                                     (Byte(b, object + 9) & 2) != 0});
    }
    bool PlacedOne(M68K &c) {
        Placed(c, 1);
        return false;
    }
    bool PlacedOther(M68K &c) {
        Placed(c, 0);
        return false;
    }
    bool Listed(M68K &) {
        if (g_placing.any) {
            std::stable_sort(g_placing.outside.begin(), g_placing.outside.end(), [](const auto &a, const auto &c) { return a.order < c.order; });
            g_listed = std::move(g_placing);
            g_placing = {};
        }
        return false;
    }
    bool Drawn(M68K &) {
        g_drawn = g_listed;
        return false;
    }

    void AddOutside(Board &b) {
        for (const Outside &one : g_drawn.outside) {
            if (one.picture < 2 || one.picture >= kPictureCount) {
                continue;
            }
            const uint32_t table = one.turned ? kPicturesTurned : kPictures, at = table + ring::RomWord(b, table + one.picture * 2);
            const int across = ring::RomWord(b, at) + 1, down = ring::RomWord(b, at + 2) + 1, left = one.x - ring::RomWord(b, at + 4);
            for (int i = 0; i < across; i++) {
                NeoVideo::StageColumn made{};
                made.sprite = one.front ? 0xC8 : 0x32;
                made.x = left + i * 16, made.y = one.y & 511, made.rows = std::min(down, 32);
                if (made.x <= -NeoVideo::kWideWidth || made.x >= 2 * NeoVideo::kWideWidth) {
                    continue;
                }
                for (int row = 0; row < made.rows; row++) {
                    made.words[row * 2] = ring::RomWord(b, at + 6 + static_cast<uint32_t>(i * down + row) * 2);
                    made.words[row * 2 + 1] = static_cast<uint16_t>(one.attributes | (one.turned ? 1 : 0));
                }
                b.video.columns.push_back(made);
            }
        }
    }
    // How many of a plane's columns have something in them: the far one's last can be one tile over and over, which is
    // black, and never comes into the board's picture
    int Filled(Board &b, uint32_t map, int across, int down) {
        for (; across > 21; across--) {
            const uint32_t column = map + static_cast<uint32_t>((across - 1) * down) * 4;
            for (int i = 1; i < down; i++) {
                if (ring::RomWord(b, column + static_cast<uint32_t>(i) * 4) != ring::RomWord(b, column)) {
                    return across;
                }
            }
        }
        return across;
    }

    void PlaceColumns(Board &b) {
        b.video.columns.clear();
        for (const uint32_t plane : kPlanes) {
            const int across = Word(b, plane + 8), down = std::min<int>(Word(b, plane + 0x0A), 32), x = Word(b, plane + 0x0E);
            const int first = Word(b, plane + 2), head = first + Word(b, plane + 0x10);
            if (Word(b, plane) == 0 || across == 0 || down == 0) {
                continue;
            }
            const bool round = Byte(b, kStage) == kEagle && plane == kPlanes[0];
            const uint32_t map = Long(b, plane + 4);
            const int filled = plane == kPlanes[0] ? Filled(b, map, across, down) : across;
            ring::KeepInside(b, -x, round ? 0x10000 : std::max(filled * 16, x + 320));
            for (int column = (x >> 4) - 8; column < (x >> 4) + 30; column++) {
                const int from = column >= across && round ? column - 32 : column;
                if ((column >= x >> 4 && column < (x >> 4) + kShown) || from < 0 || from >= across) {
                    continue;
                }
                NeoVideo::StageColumn made{};
                made.sprite = first, made.x = column * 16 - x, made.rows = down;
                made.y = (0x200 - (b.video.s.vram[0x8200 + head] >> 7)) & 511;
                for (int i = 0; i < down * 2; i++) {
                    made.words[i] = ring::RomWord(b, map + static_cast<uint32_t>(from * down * 2 + i) * 2);
                }
                b.video.columns.push_back(made);
            }
        }
        AddOutside(b);
        ring::Sort(b);
    }
    bool Scenery(Board &b) {
        b.video.beforeScene = [](void *board) { PlaceColumns(*static_cast<Board *>(board)); };
        b.video.beforeSceneOf = &b;
        b.video.fixEdges = true; // (the black that closes and opens on a scene is the fix layer's)
        return true;
    }

    // A coin and Start past the credits and the title, and A through the choice of a player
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
                AddHook(kStagePc, "stage begins", StageBegins);
                AddHook(kPlayerHitsPc, "a player's attack tested", Hits);
                AddHook(kEnemyHitsPc, "an enemy's attack tested", Hits);
                AddHook(kPlacedPc, "one placed", PlacedOne);
                AddHook(kPlacedOtherPc, "one placed", PlacedOther);
                AddHook(kListedPc, "all placed", Listed);
                AddHook(kDrawnPc, "sprites drawn", Drawn);
            }
        };
        f.stage = CurrentStage;
        f.canStart = [](const Board &b) { return b.frame >= 320; };
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.infiniteHealth = InfiniteHealth;
        f.infiniteLives = InfiniteLives;
        f.score = Score;
        f.scenery = Scenery;
        f.boxes = ReadBoxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = beat::MakeGame(Facts());
        // (its own sound program: C0 to CD the songs, 20 ends them, 26 to 40 their volume, 55 nothing)
        g.soundtrack = {Soundtrack::Driver::Range, 0, 0, 0xC0, 0xCE, 0x20};
        g.soundtrack.noopCmd = 0x55;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
