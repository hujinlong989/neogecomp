// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// King of the Monsters (1991, SNK): facts for the beat-'em-up toolkit (runtime/beat.h).
//
// Work RAM notes (found from RAM logs of a scripted game, checked in the game's 68000 code):
//   0x100038 (u16)       : what the game does now (its routines' table is at 006C66): 4 is a match, from its city's screen
//                          to its result; 0x10003A (u16) the step of it (001372): 0 begins the match, 4 fights it
//   0x101FAE (u16)       : the match, 0 to 11: the six cities, twice
//   0x101FB4 (u32)       : the clock, in frames (007A10 counts it down); full: the board's own setting, 0x10FD84, which is
//                          minutes and seconds in BCD
//   0x101FBE (u16)       : who plays: 0 one player, 1 two together, 2 one against the other
//   0x101FF4 (u32)       : player 1's score, BCD
//   0x10202E, 0x10212E   : the two players' monsters: +0 (u8) which one, 0 none; +3C (u16) strength, 003C when full
//   0x101FC6, 0x101FC7   : the two players' choices of monster (u8 each, 1 to 6), given to those as a match begins (007470)
//   0x1099E0 (16 bytes)  : who the opponents of these six matches are (005D26 fills it at the first match and the seventh)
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

    constexpr uint32_t kMode = 0x100038, kStep = 0x10003A, kMatch = 0x101FAE, kClock = 0x101FB4, kPlayers = 0x101FBE;
    constexpr uint32_t kScore = 0x101FF4;
    constexpr uint32_t kMonsters[2] = {0x10202E, 0x10212E}, kStrength = 0x3C;
    constexpr uint32_t kFirstMonster = 0x102020, kOpponents = 0x1099E0;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6, kTimeSetting = 0x10FD84;
    constexpr uint16_t kStrengthFull = 0x3C, kPlaysMatch = 4, kFights = 4, kVersus = 2;
    constexpr uint64_t kBooted = 300;
    constexpr int kMatches = 12, kRound = 6;

    constexpr uint32_t kBeginMatchPc = 0x00138E;  // step 0: the match whose number is at kMatch
    constexpr uint32_t kFirstOrder = 0x005D7A;    // the opponents of the first six, 16 bytes for each monster of player 1's
    constexpr uint32_t kSecondOrder = 0x005DEA;   // and of the last six

    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= kBooted && Byte(b, kBiosMode) == 2 &&
               (Byte(b, kBiosPlayers) == 1 || Byte(b, kBiosPlayers + 1) == 1);
    }
    int CurrentStage(const Board &b) {
        const uint16_t match = Word(b, kMatch);
        return InGame(b) && Word(b, kMode) == kPlaysMatch && Word(b, kPlayers) != kVersus && match < kMatches ? match : -1;
    }
    bool Fights(const Board &b) {
        return InGame(b) && Word(b, kMode) == kPlaysMatch && Word(b, kStep) == kFights;
    }

    // What the viewer wants, for the hooks: good only until the frame after the one it was asked in
    struct Wanted {
        uint64_t chosen = 0, viewed = 0;
        int stage = 0, character = 0;
        uint32_t frame = 0;
    } g_wanted;

    // The first match of a new game: the chosen one (0 is only ever the first's number). The game fills in the opponents
    // at the first match and the seventh alone, so the ones between have them filled in here
    bool BeginMatch(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int stage = beat::TargetStage(b);
        if (stage > 0 && stage < kMatches && CurrentStage(b) == 0) {
            const uint8_t mine = Byte(b, kMonsters[0]) != 0 ? Byte(b, kMonsters[0]) : Byte(b, kMonsters[1]);
            const uint32_t order = stage < kRound ? kFirstOrder + 16u * Byte(b, kFirstMonster) : kSecondOrder + 16u * mine;
            for (uint32_t i = 0; i < 16; i++) {
                beat::SetByte(b, kOpponents + i, b.program[order + i]);
            }
            SetWord(b, kMatch, static_cast<uint16_t>(stage));
        }
        return false;
    }

    // --- The model viewer (runtime/model.h) ---
    // What a monster does (+26 of its block) names up to four animations, one after another (00E226: its table by the longs at
    // 050000, four words for each; 8000 the last). An animation is up to eight pictures, words at 051860 (8000 the last), each
    // for as long as the byte at 053240 says and a frame more (00BEEE); a picture's record (001EA0) is by the longs at 0585A8:
    // its columns and rows less one, two bytes, then for each row the tiles' high byte, the palette, five bytes, and the tiles
    constexpr uint32_t kActions = 0x050000, kPictures = 0x051860, kTimes = 0x053240, kRecords = 0x0585A8;
    constexpr int kActionsEach = 112, kInAction = 4, kInAnimation = 8;
    constexpr uint32_t kChoices = 0x101FC6, kCamera = 0x106C6E;
    constexpr uint32_t kX = 0x10, kDepth = 0x14, kHeight = 0x18, kDoes = 0x26, kDoesStep = 0x2A;
    constexpr uint32_t kInTurn = 0x2C, kPictureStep = 0x2E, kPicture = 0x30, kLeft = 0x3A;
    constexpr uint32_t kShownFor = 0x00BF24; // (in a monster's own frame: the time its picture has left counted down)
    constexpr uint32_t kDrawObject = 0x001E82, kVersusCity = 0x005AAC;
    constexpr uint32_t kArmy = 0x10342E, kArmyEnd = 0x10402E;
    constexpr int kMiddle = 0x280, kMiddleDepth = 0x48, kBottom = 242;
    constexpr uint8_t kPalettes[] = {0x16, 0x10, 0x1C, 0x28, 0x2E, 0x22}, kOthers = 0x3A;

    struct Shot {
        uint32_t picture = 0;
        int time = 0;
        bool Same(const Shot &o) const { return picture == o.picture; }
    };
    using Shown = model::Shown<Shot>;
    // The first of a monster's actions with the same animations as this one, 0: none
    uint32_t ScriptOf(const Board &b, int character, int, int index) {
        const uint32_t table = model::RomLong(b, kActions + 4u * static_cast<uint32_t>(character + 1));
        const auto same = [&](uint32_t one, uint32_t other) {
            return model::RomLong(b, one) == model::RomLong(b, other) && model::RomLong(b, one + 4) == model::RomLong(b, other + 4);
        };
        const uint32_t wanted = table + 8u * static_cast<uint32_t>(index);
        if (!model::RomWord(b, wanted)) {
            return 0;
        }
        for (uint32_t at = table; at < wanted; at += 8) {
            if (same(at, wanted)) {
                return at;
            }
        }
        return wanted;
    }
    bool DrawnIn(const Board &b, uint32_t picture, uint8_t palette) {
        const uint32_t at = model::RomLong(b, kRecords + 4 * picture);
        const uint32_t across = b.program[at] + 1u, down = b.program[at + 1] + 1u, row = (7 + across + 1) & ~1u;
        for (uint32_t r = 0; r < down; r++) {
            const uint32_t tiles = at + 4 + r * row;
            for (uint32_t n = 0; n < across && b.program[tiles + 1] == palette; n++) {
                if (b.program[tiles + 7 + n] != 0xFF) {
                    return true;
                }
            }
        }
        return false;
    }
    Shown Expand(const Board &b, int character, uint32_t script) {
        Shown s;
        for (uint32_t n = 0; n < kInAction; n++) {
            const uint32_t word = model::RomWord(b, script + 2 * n), animation = word & 0xFFF;
            for (uint32_t i = 0; word && i < kInAnimation; i++) {
                const uint32_t picture = model::RomWord(b, kPictures + 16 * animation + 2 * i);
                // (a monster without an action of its own for something has another's there: Rocky's, most often)
                if (DrawnIn(b, picture & 0xFFF, kPalettes[character]) || DrawnIn(b, picture & 0xFFF, kOthers)) {
                    s.steps.push_back({picture & 0xFFF, b.program[kTimes + animation] + 1});
                }
                if (picture & 0x8000) {
                    break;
                }
            }
            if (!word || word & 0x8000) {
                break;
            }
        }
        s.round = script == model::RomLong(b, kActions + 4u * static_cast<uint32_t>(character + 1)) ? 0 : -1; // (standing goes on)
        return s;
    }
    using States = model::Scripts<Shot, ScriptOf, Expand, 1, kActionsEach>;

    // A monster's picture has some time left, or none (A0 its block): the one chosen for as long as it is, and nothing else
    bool KeepPicture(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (b.frame > g_wanted.viewed || !g_wanted.frame || (c.a[0] & 0xFFFFFF) != kMonsters[0]) {
            return false;
        }
        const Shot shot = States::StepOf(b, g_wanted.character, g_wanted.frame);
        if (shot.picture) {
            SetWord(b, kMonsters[0] + kPicture, static_cast<uint16_t>(shot.picture));
        }
        Return(c);
        return true;
    }
    // An object about to be drawn (A0 its block): not the second monster
    bool DrawObject(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        if (b.frame > g_wanted.viewed || (c.a[0] & 0xFFFFFF) != kMonsters[1]) {
            return false;
        }
        Return(c);
        return true;
    }
    void ShowFrame(Board &b, int character, uint32_t frame) {
        const uint32_t at = kMonsters[0];
        if (!frame != !g_wanted.frame) {
            // (standing, from its beginning, before and after)
            for (const uint32_t word : {kDoes, kDoesStep, kInTurn, kPictureStep, kPicture, kHeight}) {
                SetWord(b, at + word, 0);
            }
            beat::SetByte(b, at + kLeft, 0);
        }
        g_wanted.frame = frame;
        g_wanted.character = character;
    }
    void Keep(Board &b, bool) { // (its shadow is in its own pictures)
        g_wanted.viewed = b.frame + 1;
        const uint32_t one = kMonsters[0], two = kMonsters[1];
        SetWord(b, two + kX, static_cast<uint16_t>(Word(b, one + kX) + 8));
        SetWord(b, two + kDepth, Word(b, one + kDepth));
        SetWord(b, two + kHeight, 0x100); // (far above it: not to be hit, and not to push it away)
        // (nor the army: its planes and what they fire knock the monsters about. An object is over at 0, 00E222)
        for (uint32_t at = kArmy; at < kArmyEnd; at += 0x100) {
            beat::SetByte(b, at, 0);
        }
    }
    const model::Description &Model() {
        static const model::Description d = [] {
            model::Description m;
            m.characters = {"Woo", "Geon", "Beetle Mania", "Rocky", "Poison Ghost", "Astro Guy"};
            m.stages = {"Tokyo", "Okayama by night", "Kobe by night", "Kyoto", "Osaka by night", "Hiroshima",
                        "Kobe", "Kyoto in the snow", "Osaka", "Hiroshima by night", "Okayama", "Tokyo by night"};
            m.choose = [](Board &b, int character, int stage) {
                g_wanted.chosen = b.frame + 1;
                g_wanted.stage = stage;
                beat::SetByte(b, kChoices, static_cast<uint8_t>(character + 1));
                beat::SetByte(b, kChoices + 1, static_cast<uint8_t>((character + 1) % 6 + 1));
            };
            m.ready = Fights;
            m.begin = [](Board &b) {
                g_wanted.frame = 0;
                SetWord(b, kMonsters[0] + kX, kMiddle);
                SetWord(b, kMonsters[0] + kDepth, kMiddleDepth);
            };
            m.keep = Keep;
            States::Fill(m);
            m.showFrame = ShowFrame;
            m.kind = [](uint8_t palette) {
                return std::find(std::begin(kPalettes), std::end(kPalettes), palette) != std::end(kPalettes) || palette == kOthers
                           ? NeoVideo::Parts::Model
                           : NeoVideo::Parts::Stage;
            };
            m.anchor = [](const Board &b, int &x, int &y) {
                const uint32_t at = kMonsters[0];
                x = 32 + Word(b, at + kX) - Word(b, kCamera + 6);
                y = kBottom - (Word(b, at + kDepth) + Word(b, at + kHeight) - Word(b, kCamera + 0xA));
            };
            return m;
        }();
        return d;
    }

    // Hit boxes, as 00A808 tests two of them: every picture has 16 bytes at 03546E: where its attack is, one point (+0 how
    // far ahead, +1 how far up), and its body (+3 behind, +4 ahead, +5 down, +6 up, from the middle of the monster), both
    // tested only if the two stand within 0C of each other in depth (+1E). A monster's attack is out while bit 6 of its +30 is set
    constexpr uint32_t kBoxes = 0x03546E, kShown = 0x28, kFacesRight = 0x34, kSpace = 0x100;
    constexpr uint32_t kLiveOnes = 0x10202E, kLiveCount = 20, kArmed = 0x30, kStates = 0x00A43A;
    constexpr uint32_t kBlowPc = 0x00A30E;  // a monster's attack (A0), out and not landed yet, is tested against the others
    constexpr uint32_t kShotPc = 0x00AD58;  // and what was thrown or fired (A0) against the monsters
    uint32_t BoxAt(const Board &b, uint32_t object) {
        return kBoxes + (Word(b, object + kShown) & 0xFFFu) * 16;
    }
    int BoxByte(const Board &b, uint32_t at) {
        return static_cast<int8_t>(b.program[at]);
    }
    HitBox BoxOn(const Board &b, uint32_t object, int left, int right, int down, int up, HitBox::Kind kind) {
        // (its middle, where 00211E draws it: a shake of the ground moves it only as it stands on it)
        const uint16_t shake = Word(b, object + kHeight) == 0 || (Byte(b, object + 0x3B) & 0x30) != 0 ? Word(b, kCamera + 0x1C) : 0;
        const int x = 32 + static_cast<int16_t>(Word(b, object + kX) - Word(b, kCamera + 6) - Word(b, kCamera + 0x2A));
        const int y = 192 - static_cast<int16_t>(Word(b, object + kDepth) + Word(b, object + kHeight) - Word(b, kCamera + 0xA) - shake);
        HitBox out{};
        out.x0 = static_cast<float>(x - left), out.x1 = static_cast<float>(x + right + 1);
        out.y0 = static_cast<float>(y - up), out.y1 = static_cast<float>(y + down + 1);
        out.kind = kind;
        out.owner = object == kMonsters[0] ? 0 : 1;
        return out;
    }
    HitBox PointOf(const Board &b, uint32_t object, HitBox::Kind kind) {
        const uint32_t at = BoxAt(b, object);
        const int ahead = Byte(b, object + kFacesRight) & 1 ? BoxByte(b, at) : -BoxByte(b, at), up = BoxByte(b, at + 1);
        return BoxOn(b, object, 2 - ahead, 2 + ahead, 2 - up, 2 + up, kind); // (a point: five across to be seen)
    }
    bool Blow(M68K &c) {
        const Board &b = static_cast<const Board &>(c.bus);
        beat::Strike(b, c.a[0], PointOf(b, c.a[0], HitBox::Attack));
        return false;
    }
    bool ShotTested(M68K &c) {
        const Board &b = static_cast<const Board &>(c.bus);
        beat::Strike(b, c.a[0], PointOf(b, c.a[0], HitBox::ShotAttack));
        return false;
    }
    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!Fights(b)) {
            return;
        }
        for (uint32_t i = 0; i < kLiveCount; i++) {
            const uint32_t one = kLiveOnes + i * kSpace;
            const uint8_t who = Byte(b, one);
            const uint16_t does = Word(b, one + kDoes);
            // (what it does may keep it from being hit: 00A41E)
            if (who == 0 || who >= 0x10 || (does < 0x80 && b.program[kStates + does] != 0)) {
                continue;
            }
            const uint32_t at = BoxAt(b, one);
            const bool right = Byte(b, one + kFacesRight) & 1;
            const int one3 = BoxByte(b, at + 3), one4 = BoxByte(b, at + 4);
            out.push_back(BoxOn(b, one, right ? one4 : one3, right ? one3 : one4, BoxByte(b, at + 5), BoxByte(b, at + 6), HitBox::Hurt));
        }
        beat::AddStrikes(b, out);
    }

    // One player against the other: the city, the first or the last by turns (D0); or the one the model viewer wants
    bool VersusCity(M68K &c) {
        const Board &b = static_cast<Board &>(c.bus);
        if (b.frame <= g_wanted.chosen) {
            c.d[0] = static_cast<uint32_t>(g_wanted.stage);
        }
        return false;
    }

    void InfiniteHealth(Board &b) {
        for (const uint32_t monster : kMonsters) {
            const uint16_t strength = Word(b, monster + kStrength);
            if (Fights(b) && Byte(b, monster) != 0 && strength > 0 && strength < kStrengthFull) {
                SetWord(b, monster + kStrength, kStrengthFull);
            }
        }
    }

    void InfiniteTime(Board &b) {
        const uint32_t now = beat::Long(b, kClock);
        const uint32_t full = beat::FromBcd(Byte(b, kTimeSetting)) * 3600 + beat::FromBcd(Byte(b, kTimeSetting + 1)) * 60;
        if (Fights(b) && now > 0 && now < full) {
            SetWord(b, kClock, static_cast<uint16_t>(full >> 16));
            SetWord(b, kClock + 2, static_cast<uint16_t>(full));
        }
    }

    // Widescreen: the city is sprites 1-54, a column of tiles each, all there from the match's beginning
    void PlaceColumns(Board &b) {
        b.video.columns.clear();
        b.video.viewLeft = b.video.SettledView();
        ring::AddLoaded(b, 1, 54);
    }
    bool Scenery(Board &b) {
        b.video.beforeScene = [](void *board) { PlaceColumns(*static_cast<Board *>(board)); };
        b.video.beforeSceneOf = &b;
        return true;
    }

    // A coin, Start, and A through How to play and the choice of monster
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

    // The characters' colours: everyone's on the board all the time, six for each monster
    const colours::Description &TheColours() {
        static const colours::Description d = [] {
            colours::Description c = colours::Standing<kotm::kColourParts,
            [](uint8_t palette, [[maybe_unused]] int set) { return static_cast<uint8_t>(palette + set); },
            [](uint8_t palette) { return 0x01FE00 + 32u * palette; }>({"Colour 1", "Colour 2", "Colour 3", "Colour 4", "Colour 5", "Colour 6"});
            return c;
        }();
        return d;
    }

    beat::Facts Facts() {
        beat::Facts f;
        f.stages = {"Match 1", "Match 2", "Match 3", "Match 4", "Match 5", "Match 6",
                    "Match 7", "Match 8", "Match 9", "Match 10", "Match 11", "Match 12"};
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(kBeginMatchPc, "begin match", BeginMatch);
                AddHook(kBlowPc, "blow tested", Blow);
                AddHook(kShotPc, "shot tested", ShotTested);
                AddHook(kVersusCity, "city against each other", VersusCity);
                AddHook(kShownFor, "picture chosen", KeepPicture);
                AddHook(kDrawObject, "drawn or not", DrawObject);
            }
        };
        f.stage = CurrentStage;
        f.canStart = [](const Board &b) { return b.frame >= 320; };
        f.inGame = InGame;
        f.unseenTo = UnseenTo;
        f.infiniteHealth = InfiniteHealth;
        f.infiniteTime = InfiniteTime;
        f.score = [](const Board &b) { return InGame(b) ? beat::FromBcd(beat::Long(b, kScore)) : 0; };
        f.scenery = Scenery;
        f.boxes = ReadBoxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::ShotAttack;
        f.model = &Model();
        f.colours = &TheColours();
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = beat::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0xD84A, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
