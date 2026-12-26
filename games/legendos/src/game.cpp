// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Legend of Success Joe (1991, Wave): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (from the game's 68000 code, checked in RAM logs of a scripted game):
//   0x100300, 0x100700       : player 1's and player 2's blocks (two players take turns, a chapter each)
//     +04 (u16)              : the chapter, 0-9, in its low digit (the odd ones in the ring); FFFF nobody; 8000 added after a loss
//     +62, +64 (u16)         : life and life as drawn, 78 hex when full
//     +82, +86 (u32)         : score and score as drawn, in hundreds
//   0x10FDAF (u8)            : the BIOS's mode, 2 while a game is under way
#include "colour_parts.h"
#include "../../../runtime/beat.h"
#include "../../../runtime/native68k.h"
#include "../../../runtime/script_model.h"
#include "songs.h"

#include <algorithm>

namespace neogecomp {

namespace {
    using beat::Byte;
    using beat::Long;
    using beat::SetWord;
    using beat::Word;

    constexpr uint32_t kPlayers = 0x100300, kPlayerSize = 0x400, kChapter = 0x04, kLife = 0x62, kLifeDrawn = 0x64, kScore = 0x82;
    constexpr uint32_t kFlags = 0x100000, kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint64_t kBooted = 300;
    constexpr int kChapters = 10;
    constexpr uint16_t kNobody = 0xFFFF, kLifeFull = 0x78;

    constexpr uint32_t kChapterPc = 0x000BFE; // a chapter begins, the player's block in A5

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    // (whose turn it is, as 00183E has it)
    uint32_t Player(const Board &b) {
        return kPlayers + (Byte(b, kFlags + 1) & 0x20 ? kPlayerSize : 0);
    }
    int CurrentStage(const Board &b) {
        const uint16_t chapter = Word(b, Player(b) + kChapter);
        return InGame(b) && chapter != kNobody && (chapter & 0xF) < kChapters ? chapter & 0xF : -1;
    }

    // --- The model viewer (runtime/model.h): Joe, in the chapters, as they are played, with nobody else there ---
    // What Joe does (00BD0A) is a script by the longs at 00BE72 (8 its first number): a word, how many poses, then for each a
    // byte, the frame it begins on, and its number; +1A of his block has the script, +20 the frame (00C89C). A pose is 14h bytes
    // in the ring's table (010000) or the street's (010AA0): up to three pictures by their addresses, where they are drawn, and
    // at +13 the colours they are in: 0-3 are the boxer's, 4 and up those of his clothes
    constexpr uint32_t kScripts = 0x00BE72, kRingPoses = 0x010000, kStreetPoses = 0x010AA0, kPoseSize = 0x14;
    constexpr int kScriptsEach = 68, kMostPoses = 16, kClothes = 4;
    constexpr uint32_t kOldMan = 0x060000, kOldManEnd = 0x0602C0; // (his pictures)
    constexpr uint32_t kX = 0x06, kY = 0x0A, kViewX = 0x0E, kViewY = 0x12, kScript = 0x1A, kPoseNow = 0x34, kAsideX = 0x36, kAsideY = 0x3A;
    constexpr uint32_t kClock = 0x68, kColours = 0x6C;
    constexpr uint32_t kOthers = 0x100, kNotThere = 0x8011; // (at +4: not in the fight, and not drawn)
    constexpr uint32_t kPose = 0x00C8F0, kNoPose = 0x00C91C, kPosed = 0x00C976; // (Joe's next pose found, D2, in the table at A0)
    constexpr uint8_t kPalettes[] = {0x26, 0x27, 0x34, 0x78, 0xBE}; // (his skin; his clothes, the first chapter's and the others'; his gloves)
    // (the places there are: every fight in the ring is in the same one)
    constexpr uint8_t kPlaces[] = {0, 1, 2, 4, 6, 8};
    constexpr int kMiddle = 44, kFeet = 126; // (from where his pictures are drawn, 005010)
    constexpr uint32_t kReferee = 0x96; // (his first sprite, 009B78: the others go with it)
    constexpr uint32_t kFightFrame = 0x0042F4;

    // What the viewer wants, for the hooks: good only until the frame after the one it was asked in
    struct Wanted {
        uint64_t chosen = 0, viewed = 0, fought = 0;
        int stage = 0;
        uint32_t frame = 0;
    } g_wanted;

    struct Pose {
        uint32_t number = 0;
        int time = 0;
        bool Same(const Pose &o) const { return number == o.number; }
    };
    using Shown = model::Shown<Pose>;
    uint32_t ScriptOf(const Board &b, int, int, int index) {
        const uint32_t at = model::RomLong(b, kScripts + 4u * static_cast<uint32_t>(index)), poses = model::RomWord(b, at);
        if (!poses || poses > kMostPoses) {
            return 0; // (some numbers have none)
        }
        for (int other = 0; other < index; other++) {
            const uint32_t as = model::RomLong(b, kScripts + 4u * static_cast<uint32_t>(other));
            if (std::equal(b.program.begin() + at, b.program.begin() + at + 2 + 2 * poses, b.program.begin() + as)) {
                return as;
            }
        }
        return at;
    }
    Shown Expand(const Board &b, int, uint32_t script) {
        Shown s;
        const uint32_t poses = model::RomWord(b, script);
        for (uint32_t n = 0; n < poses; n++) {
            const uint32_t at = script + 2 + 2 * n, number = b.program[at + 1];
            const int time = n + 1 < poses ? b.program[at + 2] - b.program[at] : 0;
            s.steps.push_back({number + 1, time > 0 ? time : 8});
        }
        s.round = -1;
        return s;
    }
    using Scripts = model::Scripts<Pose, ScriptOf, Expand, 1, kScriptsEach>;

    // (both tables have poses of the other's pictures, in the wrong colours here, and of an old man with a stick, in Joe's:
    // a script with one is left out)
    uint32_t AnimationAt(const Board &b, int character, int list, int index) {
        const uint32_t first = Scripts::AnimationAt(b, character, list, index);
        if (!first) {
            return 0;
        }
        const bool ring = CurrentStage(b) & 1;
        for (const Pose &pose : Scripts::Of(b, character, index).steps) {
            const uint32_t at = (ring ? kRingPoses : kStreetPoses) + (pose.number - 1) * kPoseSize;
            const uint32_t picture = model::RomLong(b, at);
            if ((b.program[at + 0x13] < kClothes) != ring || (picture >= kOldMan && picture < kOldManEnd)) {
                return 0;
            }
        }
        return first;
    }

    // Where Joe is drawn, from where he is
    void Aside(Board &b, int x, int y) {
        SetWord(b, Player(b) + kAsideX, static_cast<uint16_t>(x));
        SetWord(b, Player(b) + kAsideY, static_cast<uint16_t>(y));
    }

    // Whoever is to be drawn (A4 the block, D0 the first sprite): Joe in the pose chosen
    bool ChoosePose(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        if (b.frame > g_wanted.viewed || (c.a[4] & 0xFFFFFF) != Player(b)) {
            return false;
        }
        // (his sprites are only made ready as his colours change; the other's place in front, taken with a punch, has none ready)
        SetWord(static_cast<Board &>(c.bus), (c.a[4] & 0xFFFFFF) + kColours, 0xFFFF);
        if (!g_wanted.frame) {
            return false;
        }
        const Pose pose = Scripts::StepOf(b, 0, g_wanted.frame);
        if (!pose.number) {
            return false;
        }
        c.d[2] = pose.number - 1;
        // (knocked down he is drawn from where the fall has taken him, 38h lower and 20h back from where he gets up)
        const bool down = b.program[(c.a[0] & 0xFFFFFF) + (pose.number - 1) * kPoseSize + 0x13] % kClothes;
        Aside(static_cast<Board &>(c.bus), down ? -0x20 : 0, down ? 0x38 : 0);
        c.pc = kPosed;
        return true;
    }
    // (no new pose this frame: the last again, for the same reason)
    bool SamePose(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        if (b.frame > g_wanted.viewed || (c.a[4] & 0xFFFFFF) != Player(b)) {
            return false;
        }
        c.d[2] = Word(b, Player(b) + kPoseNow);
        c.pc = kPosed;
        return true;
    }
    bool FightFrame(M68K &c) {
        g_wanted.fought = static_cast<Board &>(c.bus).frame;
        return false;
    }
    void Keep(Board &b, bool) {
        g_wanted.viewed = b.frame + 1;
        const uint32_t joe = Player(b);
        const bool ring = CurrentStage(b) & 1;
        for (uint32_t n = 1; n < (ring ? 2 : 4); n++) {
            const uint32_t at = joe + n * kOthers;
            if (ring) {
                beat::SetByte(b, at + 5, static_cast<uint8_t>(Byte(b, at + 5) | 0x10));
                SetWord(b, at + kX, static_cast<uint16_t>(Word(b, joe + kX) + 0x100));
                SetWord(b, at + kLife, kLifeFull);
            } else {
                SetWord(b, at + kChapter, kNotThere);
                SetWord(b, at + kLife, 0); // (with life in the first and nobody there, the chapter would be won: 00428A)
            }
        }
        if (ring) {
            b.video.s.vram[0x8200 + kReferee] &= ~0x3F; // (no lines high)
        }
        SetWord(b, joe + kClock, 0);
    }
    const model::Description &Model() {
        static const model::Description d = [] {
            model::Description m;
            m.characters = {"Joe"};
            m.stages = {"Back alley", "Ring", "Locker room", "Shopping street", "Garden at night", "Airport"};
            m.choose = [](Board &b, int, int stage) {
                g_wanted.chosen = b.frame + 1;
                g_wanted.stage = kPlaces[stage];
            };
            // (a fight's last frame may be ahead by a little: an animation saved is run through, and the board put back)
            m.ready = [](const Board &b) { return CurrentStage(b) >= 0 && g_wanted.fought + 3 > b.frame && g_wanted.fought < b.frame + 200; };
            m.begin = [](Board &b) {
                g_wanted.frame = 0;
                SetWord(b, Player(b) + kX, static_cast<uint16_t>(Word(b, Player(b) + kViewX) + 160 - kMiddle)); // (the picture's middle)
            };
            m.keep = Keep;
            Scripts::Fill(m);
            m.animationAt = AnimationAt;
            m.showFrame = [](Board &b, int, uint32_t frame) {
                if (!frame && g_wanted.frame) {
                    SetWord(b, Player(b) + kScript, 0);
                    SetWord(b, Player(b) + kScript + 2, 0);
                    Aside(b, 0, 0);
                }
                g_wanted.frame = frame;
            };
            m.kind = [](uint8_t palette) {
                const bool his = std::find(std::begin(kPalettes), std::end(kPalettes), palette) != std::end(kPalettes);
                return his ? NeoVideo::Parts::Model : NeoVideo::Parts::Stage;
            };
            m.anchor = [](const Board &b, int &x, int &y) {
                const uint32_t joe = Player(b);
                x = static_cast<int16_t>(Word(b, joe + kX) - Word(b, joe + kViewX)) + kMiddle;
                y = Word(b, joe + kY) + kFeet - (CurrentStage(b) & 1 ? 0 : static_cast<int16_t>(Word(b, joe + kViewY)));
            };
            return m;
        }();
        return d;
    }

    bool ChapterBegins(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int chapter = b.frame <= g_wanted.chosen ? g_wanted.stage : beat::TargetStage(b);
        if (InGame(b) && chapter > 0 && chapter < kChapters && Word(b, c.a[5] + kChapter) == 0 && Long(b, c.a[5] + kScore) == 0) {
            SetWord(b, c.a[5] + kChapter, static_cast<uint16_t>(chapter));
        }
        return false;
    }

    void InfiniteHealth(Board &b) {
        const uint32_t player = Player(b);
        if (CurrentStage(b) >= 0 && Word(b, player + kLife) != 0 && Word(b, player + kLife) < kLifeFull) {
            SetWord(b, player + kLife, kLifeFull);
            SetWord(b, player + kLifeDrawn, kLifeFull);
        }
    }

    // A coin, Start, and A through the opening; score attack is player 1's from Start
    int UnseenTo(Board &b, int stage) {
        if (b.frame >= 6000 || (stage < 0 ? InGame(b) : CurrentStage(b) == stage)) {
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

    // The characters' colours: on the board all the time
    const colours::Description &TheColours() {
        static const colours::Description d = [] {
            colours::Description c = colours::Standing<legendos::kColourParts,
            [](uint8_t palette, [[maybe_unused]] int set) { return palette; },
            [](uint8_t palette) { return 0x03E000 + 32u * palette; }>({"Colours"});
            return c;
        }();
        return d;
    }

    beat::Facts Facts() {
        beat::Facts f;
        for (int i = 1; i <= kChapters; i++) {
            f.stages.push_back("Chapter " + std::to_string(i));
        }
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kChapterPc, "chapter begins", ChapterBegins);
                AddHook(kFightFrame, "frame of a fight", FightFrame);
                AddHook(kPose, "pose chosen", ChoosePose);
                AddHook(kNoPose, "pose kept", SamePose);
            }
        };
        f.stage = CurrentStage;
        f.canStart = [](const Board &b) { return b.frame >= 320; };
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.infiniteHealth = InfiniteHealth;
        f.score = [](const Board &b) { return Long(b, kPlayers + kScore) * 100; };
        f.model = &Model();
        f.colours = &TheColours();
        f.chooseAfterJoin = 1;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = beat::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0xBE2E, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
