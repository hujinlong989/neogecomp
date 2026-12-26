// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// King of the Monsters 2 (1992, SNK): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (68000 A5 = 0x108000; found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x10000E, 0x100012 (u32) : the players' scores, BCD
//   0x101006 (u16)       : what the game does now (11 is a game, from its first city's name to its end)
//   0x101014 (u16)       : how far the game is, as the step of a list (040892): each stage is its name, the monster's coming and
//                          the fight; after the second and the fifth there is a bonus round of three steps too, and the
//                          last stage's fight is followed by the ending (27)
//   0x10126A (u8)        : FF = player against player
//   0x1013B8, 0x1013B9 (u8) : lives, this one too
//   0x1013D2 (u8)        : seconds left, BCD (begins at 70)
//   0x1013DA, 0x1014DA   : the players' monsters: +00 (u8) FF = none yet; +08 (u16) how big it has grown, 0 to 3;
//                          +3C (u16) strength (04CE06: how much is full at each size)
#include "colour_parts.h"
#include "../../../runtime/beat.h"
#include "../../../runtime/native68k.h"
#include "../../../runtime/ring.h"
#include "../../../runtime/script_model.h"
#include "songs.h"

#include <algorithm>

namespace neogecomp {

namespace {
    using beat::Byte;
    using beat::SetWord;
    using beat::Word;

    constexpr uint32_t kMode = 0x101006, kPart = 0x101014, kVersus = 0x10126A, kLives = 0x1013B8, kSeconds = 0x1013D2;
    constexpr uint32_t kScore = 0x10000E, kMonsters[2] = {0x1013DA, 0x1014DA}, kSize = 0x08, kStrength = 0x3C;
    constexpr uint32_t kFullStrengths = 0x04CE06;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kSubStep = 0x101016;
    constexpr uint16_t kPlays = 11, kFightOn = 8;
    constexpr uint8_t kLivesKept = 3, kSecondsFull = 0x70;
    constexpr uint64_t kBooted = 300;
    // The step each stage begins at, and the ending's
    constexpr uint16_t kParts[] = {0, 3, 9, 12, 15, 21, 24, 27};
    constexpr int kStages = 7;

    constexpr uint32_t kBeginPc = 0x002F50; // a new game about to begin, its first step just set

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int CurrentStage(const Board &b) {
        if (InGame(b) && Word(b, kMode) == kPlays && Byte(b, kVersus) == 0) {
            for (int i = 0; i < kStages; i++) {
                if (Word(b, kPart) >= kParts[i] && Word(b, kPart) < kParts[i + 1]) {
                    return i;
                }
            }
        }
        return -1;
    }

    // A new game begins at the chosen stage
    bool Begin(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = beat::TargetStage(b);
        if (stage > 0 && stage < kStages && InGame(b) && Byte(b, kVersus) == 0 && Word(b, kPart) == 0) {
            SetWord(b, kPart, kParts[stage]);
        }
        return false;
    }

    // (one player against the other, the fight under way: +16 of the step's own steps)
    bool FightsEachOther(const Board &b) {
        return InGame(b) && Word(b, kMode) == kPlays && Byte(b, kVersus) != 0 && (Word(b, kPart) & 1) != 0 && Word(b, kSubStep) == kFightOn;
    }
    void InfiniteHealth(Board &b) {
        for (const uint32_t monster : kMonsters) {
            const uint32_t at = kFullStrengths + (Word(b, monster + kSize) & 3u) * 2;
            const uint16_t strength = Word(b, monster + kStrength), full = static_cast<uint16_t>(b.program[at] << 8 | b.program[at + 1]);
            if ((CurrentStage(b) >= 0 || FightsEachOther(b)) && strength > 0 && strength < full) {
                SetWord(b, monster + kStrength, full);
            }
        }
    }
    void InfiniteLives(Board &b) {
        for (uint32_t side = 0; side < 2; side++) {
            if (CurrentStage(b) >= 0 && Byte(b, kBiosPlayers + side) == 1 && Byte(b, kLives + side) < kLivesKept) {
                beat::SetByte(b, kLives + side, kLivesKept);
            }
        }
    }
    void InfiniteTime(Board &b) {
        if ((CurrentStage(b) >= 0 || FightsEachOther(b)) && Byte(b, kSeconds) > 0 && Byte(b, kSeconds) < kSecondsFull) {
            beat::SetByte(b, kSeconds, kSecondsFull);
        }
    }

    // Hit boxes, as 00738E and 0076BC test two objects (80 bytes each: the first monster's parts, the second's, the others,
    // and the city's things), in three directions: +1C across, +20 deep, +24 up. +4E: its attack, +5A: its body, six words
    // each: left, right, near, far, down, up, turned over when +4A (u8) is not 0. +4B (u8): bits 0 to 3 = what its attack
    // is tested against, bit 7 = it is not to be hit; the attack is out while bit 5 of +16 is set (its picture's)
    constexpr uint32_t kObjects = 0x102DE4, kObjectSize = 0x80, kObjectCount = 80, kCameraX = 0x1080EC, kCameraY = 0x1080F0;
    constexpr uint32_t kAcross = 0x1C, kDeep = 0x20, kUp = 0x24, kTurned = 0x4A, kFlags = 0x4B, kAttackBox = 0x4E, kBodyBox = 0x5A;
    constexpr uint8_t kItem = 0x2D;        // an object's kind (+02): what is picked up, taken by the same test as an attack
    constexpr uint32_t kBlowPc = 0x006F68; // a part of a player's monster (A0) is tested against all it may hit
    constexpr uint32_t kHitPc = 0x0073E6;  // an object's attack (A0) is tested against one other
    HitBox BoxOf(const Board &b, uint32_t object, uint32_t box, HitBox::Kind kind) {
        const auto word = [&](uint32_t at) { return static_cast<int16_t>(Word(b, object + at)); };
        const int x = static_cast<int16_t>(Word(b, object + kAcross) - Word(b, kCameraX));
        const int y = 240 - static_cast<int16_t>(Word(b, object + kDeep) + Word(b, object + kUp) - Word(b, kCameraY));
        const bool turned = Byte(b, object + kTurned) != 0;
        HitBox out{};
        out.x0 = static_cast<float>(x + (turned ? -word(box + 2) : word(box)));
        out.x1 = static_cast<float>(x + (turned ? -word(box) : word(box + 2)) + 1);
        out.y0 = static_cast<float>(y - word(box + 10));
        out.y1 = static_cast<float>(y - word(box + 8) + 1);
        out.kind = kind;
        out.owner = Byte(b, object + 1) == 1 ? 0 : 1;
        return out;
    }
    bool IsMonster(const Board &b, uint32_t object) { // (a player's, or one of the others)
        return (Byte(b, object + 1) & 0x0B) != 0;
    }
    bool AttackOut(const Board &b, uint32_t object) {
        return (Byte(b, object + kFlags) & 0x0F) != 0 && (Byte(b, object + 0x16) & 0x20) != 0;
    }
    bool Blow(M68K &c) {
        const Board &b = static_cast<const Board &>(c.bus);
        if (IsMonster(b, c.a[0]) && AttackOut(b, c.a[0])) {
            beat::Strike(b, c.a[0], BoxOf(b, c.a[0], kAttackBox, HitBox::Attack));
        }
        return false;
    }
    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InGame(b) || Word(b, kMode) != kPlays) {
            return;
        }
        for (uint32_t i = 0; i < kObjectCount; i++) {
            const uint32_t one = kObjects + i * kObjectSize;
            if (Byte(b, one) == 0 || (Byte(b, one + 0x4C) & 0x80) != 0) { // (or it is off the picture)
                continue;
            }
            if (IsMonster(b, one)) {
                const uint32_t monster = beat::Long(b, one + 0x7C);
                if ((Byte(b, one + kFlags) & 0x80) == 0 && (Byte(b, one + 0x4C) & 0x0E) == 0 && (Byte(b, monster + 0x3F) & 0xF0) == 0) {
                    out.push_back(BoxOf(b, one, kBodyBox, HitBox::Hurt));
                }
            } else if (AttackOut(b, one)) {
                out.push_back(BoxOf(b, one, kAttackBox, Byte(b, one + 0x02) == kItem ? HitBox::Pickup : HitBox::ShotAttack));
            } else if ((Byte(b, one + kFlags) & 0x80) == 0) {
                out.push_back(BoxOf(b, one, kBodyBox, HitBox::Touch));
            }
        }
        beat::AddStrikes(b, out);
    }

    // --- The model viewer (runtime/model.h) ---
    // What an object does (+04, u16) is an animation of its kind's (+02, u8): the word by it at the kind's own table (the
    // longs at 055358). An animation's pictures go by at one speed, the frames each is shown for at 054D28 (a byte, 7F of
    // it), and begin at 0F5000 + 16 times its word at 086000, four bytes each: a word of the picture's number (0FFF), its
    // attack out (2000), the last one (1000) or round again (4000), and one of its size, columns and rows less one. The
    // size says by 0549AC and 054AAC, 054B80 where such pictures are (006E1E), a tile's two words for each place
    constexpr uint32_t kKinds = 0x055358, kSpeeds = 0x054D28, kBegins = 0x086000, kPictures = 0x0F5000;
    constexpr uint32_t kSizes = 0x0549AC, kSizeWords = 0x054AAC, kSizePictures = 0x054B80;
    constexpr int kActions = 0x71, kMostPictures = 64;
    constexpr uint8_t kPalettes[] = {0x13, 0x52, 0x10}, kSparks = 0x4B;
    constexpr uint32_t kGameMode = 0x101272, kWho[2] = {0x101275, 0x101277}, kStage = 0x107CE6, kVariant = 0x101010;
    constexpr uint32_t kKind = 0x02, kAction = 0x04, kStepNow = 0x0C, kShownFor = 0x0E, kEach = 0x10, kFlagsNow = 0x16, kAgain = 0x4D;
    constexpr uint32_t kX = 0x0A, kDepth = 0x0E, kHeight = 0x12, kActAgain = 0x26, kSafe = 0x3F;
    constexpr uint32_t kPartsEnd = 0x1031E4; // the first monster's parts: its body, its shadow, what it lets go
    constexpr uint32_t kChosenPc = 0x002EE8; // a new game's mode and monsters are taken over from the menu's
    constexpr uint32_t kRoundPc = 0x0029DA;  // a round about to be set up, its city's number just written
    constexpr uint32_t kAnimatePc = 0x006B70, kNextPicturePc = 0x006B96; // an object's (A0) animation: begun again if asked; its next picture
    constexpr uint32_t kPlacePc = 0x006268;  // an object (A0) about to be given its place on the picture
    // What the viewer wants, for the hooks: good only until the frame after the one it was asked in
    struct Wanted {
        uint64_t chosen = 0, viewed = 0;
        int stage = 0, character = 0;
        uint16_t depth = 0; // (where it stood as the viewer took it over)
        uint32_t frame = 0;
        bool shadow = true;
    } g_wanted;

    struct Shot {
        int action = 0, step = -1, time = 0;
        bool Same(const Shot &o) const { return action == o.action && step == o.step; }
    };
    using Shown = model::Shown<Shot>;
    uint32_t AnimationOf(const Board &b, int character, int action) {
        return model::RomWord(b, model::RomLong(b, kKinds + 4u * static_cast<uint32_t>(character)) + 2u * static_cast<uint32_t>(action));
    }
    uint32_t PicturesOf(const Board &b, uint32_t animation) {
        return kPictures + 16 * model::RomWord(b, kBegins + 2 * animation);
    }
    bool DrawnIn(const Board &b, uint32_t at, uint8_t palette) {
        const uint32_t number = model::RomWord(b, at) & 0xFFF, size = model::RomWord(b, at + 2);
        const uint32_t n = b.program[kSizes + ((size & 0xF) | (size & 0xF00) >> 4)], tiles = ((size >> 8) + 1) * ((size & 0xFF) + 1);
        const uint32_t from = model::RomLong(b, kSizePictures + 4 * n) + model::RomWord(b, kSizeWords + 2 * n) * number;
        for (uint32_t i = 0; i < tiles; i++) {
            const uint32_t how = model::RomWord(b, from + 4 * i + 2);
            if (how >> 8 == palette && (model::RomWord(b, from + 4 * i) != 0 || (how & 0xF0) != 0)) {
                return true;
            }
        }
        return false;
    }
    // Where an action's animation begins, + 1 for its number: 0 if it has none of its own (another action's, or not in the
    // monster's own colours: what it throws, dust, shadows)
    uint32_t ScriptOf(const Board &b, int character, int, int index) {
        const uint32_t animation = AnimationOf(b, character, index);
        for (int before = 0; before < index; before++) {
            if (AnimationOf(b, character, before) == animation) {
                return 0;
            }
        }
        for (uint32_t at = PicturesOf(b, animation), n = 0; n < kMostPictures; at += 4, n++) {
            if (DrawnIn(b, at, kPalettes[character])) {
                return static_cast<uint32_t>(index) + 1;
            }
            if (model::RomWord(b, at) & 0x5000) {
                break;
            }
        }
        return 0;
    }
    Shown Expand(const Board &b, int character, uint32_t script) {
        Shown s;
        const int action = static_cast<int>(script) - 1;
        const uint32_t animation = AnimationOf(b, character, action);
        for (uint32_t at = PicturesOf(b, animation); s.steps.size() < kMostPictures; at += 4) {
            s.steps.push_back({action, static_cast<int>(s.steps.size()), b.program[kSpeeds + animation] & 0x7F});
            if (const uint32_t flags = model::RomWord(b, at); flags & 0x5000) {
                s.round = flags & 0x1000 ? -1 : 0;
                break;
            }
        }
        return s;
    }
    using States = model::Scripts<Shot, ScriptOf, Expand, 1, kActions>;

    bool Views(const Board &b) {
        return b.frame <= g_wanted.viewed;
    }
    Shot WantedShot(const Board &b, uint32_t object) {
        return Views(b) && g_wanted.frame && (object & 0xFFFFFF) == kObjects ? States::StepOf(b, g_wanted.character, g_wanted.frame) : Shot{};
    }
    // The monster's body does what the viewer wants
    bool Animate(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (const Shot shot = WantedShot(b, c.a[0]); shot.step >= 0) {
            beat::SetByte(b, c.a[0] + kAgain, Word(b, c.a[0] + kAction) != shot.action ? 0xFF : 0);
            SetWord(b, c.a[0] + kAction, static_cast<uint16_t>(shot.action));
        }
        return false;
    }
    // and its next picture is the one wanted, now (as round again for the first, as the one before's next for another)
    bool NextPicture(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (const Shot shot = WantedShot(b, c.a[0]); shot.step >= 0) {
            SetWord(b, c.a[0] + kFlagsNow, shot.step ? 0 : 0x4000);
            SetWord(b, c.a[0] + kStepNow, static_cast<uint16_t>(std::max(shot.step - 1, 0)));
            SetWord(b, c.a[0] + kShownFor, Word(b, c.a[0] + kEach));
        }
        return false;
    }
    // Only the first monster is on the picture (what is not is far beside it), its shadow if wanted, and the city's own things
    bool Place(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const uint32_t object = c.a[0] & 0xFFFFFF;
        if (Views(b) && Byte(b, object + 1) != 0x10 && object != kObjects && (object >= kPartsEnd || !g_wanted.shadow)) {
            SetWord(b, object + kAcross, static_cast<uint16_t>(Word(b, kCameraX) + 0x2000));
        }
        return false;
    }
    bool ModeChosen(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (b.frame <= g_wanted.chosen) {
            SetWord(b, kGameMode, 2);
            beat::SetByte(b, kWho[0], static_cast<uint8_t>(g_wanted.character));
            beat::SetByte(b, kWho[1], static_cast<uint8_t>((g_wanted.character + 1) % 3));
        }
        return false;
    }
    bool RoundSetUp(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (b.frame <= g_wanted.chosen && Byte(b, kVersus) != 0) {
            // (the versus city's three, then the game's first five by the numbers they go by. Not its last two: the Lava
            // Zone burns who stands in it, and the Hide-Out is a long fall first)
            constexpr uint16_t kCities[] = {0, 2, 3, 4, 1};
            const int city = g_wanted.stage - 3;
            SetWord(b, kStage, city < 0 ? 7 : kCities[city]);
            SetWord(b, kVariant, static_cast<uint16_t>(city < 0 ? g_wanted.stage : 0));
        }
        return false;
    }
    void ShowFrame(Board &b, int character, uint32_t frame) {
        if (!frame != !g_wanted.frame) {
            // (standing, from its beginning, before and after)
            const uint32_t at = kMonsters[0];
            SetWord(b, at + kAction, 0);
            beat::SetByte(b, at + kActAgain, 0xFF);
            SetWord(b, at + kHeight, 0);
            SetWord(b, at + kHeight + 2, 0);
        }
        g_wanted.frame = frame;
        g_wanted.character = character;
    }
    void Keep(Board &b, bool shadow) {
        g_wanted.viewed = b.frame + 1;
        g_wanted.shadow = shadow;
        const uint32_t one = kMonsters[0], two = kMonsters[1];
        SetWord(b, one + kX, static_cast<uint16_t>(Word(b, kCameraX) + 160)); // (the desert's sand would draw it in)
        SetWord(b, one + kDepth, g_wanted.depth);
        SetWord(b, two + kX, Word(b, one + kX));
        SetWord(b, two + kDepth, Word(b, one + kDepth));
        SetWord(b, two + kHeight, 0x180); // (far above it)
        beat::SetByte(b, one + kSafe, 0xFF); // (nothing hits either)
        beat::SetByte(b, two + kSafe, 0xFF);
    }
    const model::Description &Model() {
        static const model::Description d = [] {
            model::Description m;
            m.characters = {"Super Geon", "Atomic Guy", "Cyber Woo"};
            m.stages = {"Battle match 1", "Battle match 2", "Battle match 3", "American City", "French City", "Grand Canyon", "Desert",
                        "Sea Bed"};
            m.choose = [](Board &b, int character, int stage) {
                g_wanted.chosen = b.frame + 1;
                g_wanted.stage = stage;
                g_wanted.character = character;
            };
            m.ready = FightsEachOther;
            m.begin = [](Board &b) {
                g_wanted.frame = 0;
                g_wanted.depth = Word(b, kMonsters[0] + kDepth);
            };
            m.keep = Keep;
            States::Fill(m);
            m.showFrame = ShowFrame;
            m.kind = [](uint8_t palette) {
                return std::find(std::begin(kPalettes), std::end(kPalettes), palette) != std::end(kPalettes) || palette == kSparks
                           ? NeoVideo::Parts::Model
                           : NeoVideo::Parts::Stage;
            };
            m.anchor = [](const Board &b, int &x, int &y) {
                const uint32_t at = kMonsters[0];
                x = static_cast<int16_t>(Word(b, at + kX) - Word(b, kCameraX));
                y = 240 - static_cast<int16_t>(Word(b, at + kDepth) + Word(b, at + kHeight) - Word(b, kCameraY));
            };
            return m;
        }();
        return d;
    }

    // Widescreen: the ground is sprites 33-96, a column of tiles each, all there from the stage's beginning, and what is
    // behind it sprites 1-32
    void PlaceColumns(Board &b) {
        b.video.columns.clear();
        b.video.viewLeft = b.video.SettledView();
        ring::AddLoaded(b, 1, 32);
        ring::AddLoaded(b, 33, 64);
    }
    bool Scenery(Board &b) {
        // (the ways down between two places are drawn for one screen only: the columns beside it have what an earlier screen
        // left there, if anything)
        const uint16_t *vram = b.video.s.vram;
        const auto shown = [&](int sprite) { return (vram[0x8200 + sprite] & 63) != 0; };
        const auto tiles = [&](int sprite) {
            int count = 0;
            for (int row = 0; row < 32; row++) {
                count += vram[sprite * 64 + row * 2] != 0;
            }
            return count;
        };
        int first = 33, last = 96;
        while (first <= last && !shown(first)) {
            first++;
        }
        while (last >= first && !shown(last)) {
            last--;
        }
        if (first > last) {
            return false;
        }
        const int beside = std::max(first > 33 ? tiles(first - 1) : 0, last < 96 ? tiles(last + 1) : 0);
        if (beside * 4 < tiles((first + last) / 2) * 3) {
            return false;
        }
        b.video.beforeScene = [](void *board) { PlaceColumns(*static_cast<Board *>(board)); };
        b.video.beforeSceneOf = &b;
        return true;
    }

    // A coin, Start, and A through the choice of game and of monster; score attack is player 1's from Start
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

    // The characters' colours: everyone's on the board all the time, two for each monster
    const colours::Description &TheColours() {
        static const colours::Description d = [] {
            colours::Description c = colours::Standing<kotm2::kColourParts,
            [](uint8_t palette, [[maybe_unused]] int set) { return static_cast<uint8_t>(palette + set); },
            [](uint8_t palette) { return 0x080000 + 32u * palette; }>({"First", "Second"});
            return c;
        }();
        return d;
    }

    beat::Facts Facts() {
        beat::Facts f;
        f.stages = {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6", "Stage 7"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kBeginPc, "new game", Begin);
                AddHook(kChosenPc, "mode chosen", ModeChosen);
                AddHook(kRoundPc, "round set up", RoundSetUp);
                AddHook(kAnimatePc, "animation", Animate);
                AddHook(kNextPicturePc, "next picture", NextPicture);
                AddHook(kPlacePc, "placed or not", Place);
                AddHook(kBlowPc, "blow tested", Blow);
                AddHook(kHitPc, "hit tested", Blow);
            }
        };
        f.stage = CurrentStage;
        f.canStart = [](const Board &b) { return b.frame >= 320; };
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.infiniteHealth = InfiniteHealth;
        f.infiniteLives = InfiniteLives;
        f.infiniteTime = InfiniteTime;
        f.score = [](const Board &b) { return InGame(b) ? beat::FromBcd(beat::Long(b, kScore)) : 0; };
        f.scenery = Scenery;
        f.model = &Model();
        f.colours = &TheColours();
        f.boxes = ReadBoxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::ShotAttack | 1u << HitBox::Touch | 1u << HitBox::Pickup;
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = beat::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x6836, 0x00, 0, 0, 0x20, 0x0A};
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x15 | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
