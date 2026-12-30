// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Twinkle Star Sprites (1996, ADK): two shooters side by side, each on a half of the screen of its own, 1P against the
// computer (Story Mode, Character Mode) or 2P (Competitive Mode). The facts of its matches for the 1v1 games' toolkit
// (runtime/sports.h): match replays, taking over a side, online sets, Start at opponent, practice aids and hit boxes.
//
// Work RAM notes (found from RAM logs and write watches of scripted matches, checked in the game's 68000 code, which keeps
// 0x108000 in a6 and addresses nearly everything from it):
//   0x10BA44 (u8)   : 1 from GO! to the K.O. (the instructions' demonstration too)
//   0x10BB00 (u8)   : the stage against the computer (0 = the first); 0x10BB01 the round (0 the first, FF the final one)
//   0x10BB02 (u8)   : the mode: 0 = Character, 1 = Story, 2 = Competitive, 3 = a second player has come in
//   0x10BB05 (u8)   : the side the lone player is on (0 = 1P, 1 = 2P)
//   0x10BB20 (u8)   : how hard the computer plays; a stage won adds 9, up to 9F (0x015100), but not with 0x10BA4A set
//   0x10BB26 (u8)   : the lone player's character (0x015724): in Story Mode 9, Princess Sprites, from stage 5 on (0x015092)
//   0x10BB27 (u8)   : the opponent of the stage, 0 = to be chosen: 0x015706 takes one of the stage's two from 0x016314
//                     (stages 0 to 3), or the stage's only one from 0x01631C (4 to 6)
//   0x10BB30, 31    : FF in a real game; what is demonstrated otherwise
//   0x10C000, 0x10D000 : each side
//     +0x05 (u8) the lone player's rounds left, +0x06 (u8) rounds won, +0x07 (u8) the character
//     +0x14 (u8) life, 0x28 = five hearts (0x016B6A); taken at 0x01E57C and 0x01E6CE
//     +0x21 (u8) bombs (0x0279E8 takes one), +0x8A (u16) how far the shot can be charged, 0x1000 to 0x3000 (0x018A60)
//     +0xC2, C3 (u8) its controls, held and pressed: the player's copied from the BIOS's, or made up by 0x020740
//     +0xD0 (u8) a person plays it, +0xD5 (u8) not 0 while it cannot be hit
//   0x100100, 0x103500 : each side's objects, 0x100 bytes each: 29 enemies and attacks; the four shots at 0x102700 /
//                     0x105B00; the player at 0x102500 / 0x105900, whose +0x7A says who plays it: 0 = nobody (its controls
//                     are cleared), 1 = a person, 2 = the computer (0x01CBBC)
//     +0x00 (u16) height, upwards, +0x02 (u16) across, in 1/128 of a pixel; +0x08 (u16) its picture, +0x21 bit 7 = mirrored
//     +0x28 (u8) in use, +0x68 (u8) a shot's that can hit; +0x95 shots hit it, +0x96 it hits the player,
//     +0x97 explosions set it off (the tests: 0x01DBAE, with 0x007964, 0x007E86 and 0x02A6AA)
//     +0x40 (u8), +0x44 (u32) its step, and the table of its steps' routines
//   0x10C8F1, 0x10C900 (and 0x1000 on) : explosions are on, and the 32 objects (words, from 0x108000) that are one
//   ROM 0x040000 + an object's picture : the picture's pointer; its box is the four words before what it points to
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "ngcd.h"
#include "songs.h"

#include <algorithm>
#include <iterator>

namespace neogecomp {

using sports::Byte;
using sports::Long;
using sports::SetByte;
using sports::SetWord;
using sports::SWord;
using sports::Word;

namespace {
    constexpr uint32_t kFighting = 0x10BA44;
    constexpr uint32_t kFixedLevel = 0x10BA4A;
    constexpr uint32_t kStage = 0x10BB00, kRound = 0x10BB01, kMode = 0x10BB02, kLoneSide = 0x10BB05;
    constexpr uint32_t kLevel = 0x10BB20, kOwn = 0x10BB26, kOpponent = 0x10BB27;
    constexpr uint32_t kDemo = 0x10BB30;
    constexpr uint32_t kSide = 0x10C000, kSideSize = 0x1000;
    constexpr uint32_t kRoundsWon = 0x06, kCharacter = 0x07, kLife = 0x14, kBombs = 0x21;
    constexpr uint32_t kCharge = 0x8A, kHeld = 0xC2, kPressed = 0xC3, kSafe = 0xD5;
    constexpr uint32_t kObjects = 0x100100, kShots = 0x102700, kPlayer = 0x102500, kHalf = 0x3400;
    constexpr uint32_t kWho = 0x7A;
    constexpr uint8_t kPerson = 1;
    constexpr uint32_t kBiosP1 = 0x10FDB6;
    constexpr uint8_t kFullLife = 0x28, kFullBombs = 2;
    constexpr uint16_t kFullCharge = 0x3000;
    constexpr uint32_t kItemTask = 0x023746; // (an item's step: it tests the player it would be taken by)
    constexpr uint32_t kSpecialTask = 0x01D65C; // (the step of an attack that tests the player itself)

    constexpr uint8_t kSprites = 9, kSpritesStage = 5; // (Load Ran becomes Princess Sprites before this stage)

    // Game-private slot in Board::featureWords (runtime/sports.cpp uses the first few)
    constexpr int kStillWord = 32;

    // The opponents (Start at opponent): each one's number in the game, and the stage it is met on
    struct Opponent {
        const char *name;
        uint8_t id, stage;
    };
    constexpr Opponent kOpponents[] = {
        {"Yan Yanyung", 3, 0}, {"Realy Till", 5, 0}, {"Nanja Monja", 7, 1}, {"Kim", 8, 1}, {"Schmit", 2, 2}, {"Tinker", 6, 2},
        {"Macky", 1, 3}, {"Griffon", 4, 3}, {"Dark Ran", 10, 4}, {"Mevious", 11, 5}, {"Memory", 12, 6}};

    uint32_t Side(uint32_t side) {
        return kSide + side * kSideSize;
    }
    uint32_t Player(uint32_t side) {
        return kPlayer + side * kHalf;
    }
    bool Person(const Board &b, uint32_t side) {
        return Byte(b, Player(side) + 0x28) != 0 && Byte(b, Player(side) + kWho) == kPerson;
    }

    // Both sides' players out in a real game, a person at one at least (the BIOS's RAM test over: it fills these too)
    bool InMatch(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kDemo) == 0xFF && Byte(b, kDemo + 1) == 0xFF &&
               Byte(b, Player(0) + 0x28) != 0 && Byte(b, Player(1) + 0x28) != 0 && (Person(b, 0) || Person(b, 1));
    }
    bool Versus(const Board &b) {
        return Byte(b, kMode) >= 2;
    }

    bool Playing(Board &b) {
        return InMatch(b) && Byte(b, kFighting) == 1;
    }

    // (against the computer one round won is the match, so the life says it; of two players, the rounds first)
    void Lives(const Board &b, int out[2]) {
        for (uint32_t side = 0; side < 2; side++) {
            out[side] = Byte(b, Side(side) + kLife) + (Versus(b) ? 1000 * Byte(b, Side(side) + kRoundsWon) : 0);
        }
    }

    int Round(const Board &b) {
        if (!InMatch(b)) {
            return 0;
        }
        if (Versus(b)) {
            return 1 + Byte(b, Side(0) + kRoundsWon) + Byte(b, Side(1) + kRoundsWon);
        }
        // (a lone player who loses a round fights the stage again, with rounds left: 0x10BB01 is 1 from the second one on)
        return Byte(b, kRound) == 0 ? 1 : 2;
    }

    int Match(const Board &b) {
        if (!InMatch(b)) {
            return 0;
        }
        const int characters = Byte(b, Side(0) + kCharacter) << 4 | Byte(b, Side(1) + kCharacter);
        return 1 + characters + (Versus(b) ? 0x1000 : Byte(b, kStage) << 8);
    }

    void GivenToPerson(Board &b, int side) {
        if ((side == 0 || side == 1) && InMatch(b)) {
            SetByte(b, Player(static_cast<uint32_t>(side)) + kWho, kPerson);
        }
    }

    // ---- Start at opponent ----

    int CurrentOpponent(const Board &b) {
        if (!InMatch(b) || Versus(b)) {
            return -1;
        }
        const uint8_t id = Byte(b, Side((Byte(b, kLoneSide) & 1u) ^ 1u) + kCharacter);
        for (size_t i = 0; i < std::size(kOpponents); i++) {
            if (kOpponents[i].id == id) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }

    // (0x015706: a stage's opponent is chosen where none is yet. A new game's first: the stage the one wanted is met on,
    // the computer as hard there as the stages before it, won, would have made it)
    bool OpponentChosen(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want < 0 || want >= static_cast<int>(std::size(kOpponents)) || Byte(b, kMode) > 1 || Byte(b, kStage) != 0 ||
            Byte(b, kOpponent) != 0) {
            return false;
        }
        const Opponent &o = kOpponents[want];
        SetByte(b, kStage, o.stage);
        SetByte(b, kOpponent, o.id);
        if (Byte(b, kMode) == 1 && o.stage > kSpritesStage) {
            SetByte(b, kOwn, kSprites);
        }
        if (Byte(b, kFixedLevel) == 0) {
            SetByte(b, kLevel, static_cast<uint8_t>(std::min(Byte(b, kLevel) + 9 * o.stage, 0x9F)));
        }
        return false;
    }

    // Start, then A through the instructions, the mode (Story is chosen already), the map and the talk
    int UnseenTo(Board &b, int) {
        if (b.frame >= 6000 || (b.frame >= 1200 && Playing(b))) {
            return -1;
        }
        if (b.frame < 900) {
            return 0;
        }
        const uint64_t t = (b.frame - 900) % 40;
        if (Byte(b, kBiosP1) != 1) {
            return t < 4 ? kUnseenCoin : t >= 16 && t < 20 ? kUnseenStart : 0;
        }
        return t % 20 < 4 ? static_cast<int>(kInButton1) : 0;
    }

    // ---- Practice aids ----

    void EndlessRound(Board &b) {
        for (uint32_t side = 0; side < 2 && Playing(b); side++) {
            SetByte(b, Side(side) + kLife, kFullLife);
        }
    }

    void EndlessBombs(Board &b) {
        for (uint32_t side = 0; side < 2 && Playing(b); side++) {
            if (Person(b, side) && Byte(b, Side(side) + kBombs) < kFullBombs) {
                SetByte(b, Side(side) + kBombs, kFullBombs);
            }
        }
    }

    void FullCharge(Board &b) {
        for (uint32_t side = 0; side < 2 && Playing(b); side++) {
            if (Person(b, side)) {
                SetWord(b, Side(side) + kCharge, kFullCharge);
            }
        }
    }

    // (kept as the frame it was last asked for in, so that it ends with the switch)
    void OpponentStill(Board &b) {
        b.featureWords[kStillWord] = static_cast<uint32_t>(b.frame);
    }

    // (0x020740: the computer's controls for the side whose record is a4)
    bool ComputerPlays(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        if (b.featureWords[kStillWord] != static_cast<uint32_t>(b.frame) || b.frame == 0 || !Playing(b)) {
            return false;
        }
        const uint32_t side = kSide + ((c.a[4] & 0xFFFFFF) == 0x109000 ? kSideSize : 0);
        SetByte(b, side + kHeld, 0);
        SetByte(b, side + kPressed, 0);
        Return(c);
        return true;
    }

    // ---- Hit boxes ----

    // (the cartridge as the 68000 sees it: the second megabyte is at 200000)
    uint32_t RomWord(const Board &b, uint32_t address) {
        const size_t at = address >= 0x200000 ? address - 0x100000 : address;
        return at + 1 < b.program.size() ? static_cast<uint32_t>(b.program[at]) << 8 | b.program[at + 1] : 0;
    }
    int RomSWord(const Board &b, uint32_t address) {
        return static_cast<int16_t>(RomWord(b, address));
    }
    uint32_t RomLong(const Board &b, uint32_t address) {
        return RomWord(b, address) << 16 | RomWord(b, address + 2);
    }

    // An object's box, cut to its side's half of the screen (what is past the edge is hidden behind the frame)
    void PushBox(const Board &b, uint32_t object, uint32_t side, HitBox::Kind kind, std::vector<HitBox> &out) {
        const uint32_t box = RomLong(b, 0x040000u + Word(b, object + 0x08)) & 0xFFFFFF;
        if (box < 0x40000 || (box >= 0x100000 && box < 0x200000) || box >= 0x300000 || (box & 1u) ||
            (RomLong(b, box - 4) == 0 && RomLong(b, box - 8) == 0)) {
            return;
        }
        const int y = Word(b, object), x = Word(b, object + 0x02);
        const int right = RomSWord(b, box - 8), bottom = RomSWord(b, box - 6), left = RomSWord(b, box - 4), top = RomSWord(b, box - 2);
        const bool mirrored = (Byte(b, object + 0x21) & 0x80u) != 0;
        const auto across = [](int raw) { return static_cast<float>(raw) / 128.0f - 128.0f; };
        const auto down = [](int raw) { return 352.0f - static_cast<float>(raw) / 128.0f; };
        float x0 = across(mirrored ? x - right : x + left), x1 = across(mirrored ? x - left : x + right);
        float y0 = down(y - top), y1 = down(y - bottom);
        if (x1 < x0) {
            std::swap(x0, x1);
        }
        if (y1 < y0) {
            std::swap(y0, y1);
        }
        const float from = side == 0 ? 16.0f : 168.0f, to = side == 0 ? 152.0f : 304.0f;
        x0 = std::max(x0, from), x1 = std::min(x1, to);
        y0 = std::max(y0, 0.0f), y1 = std::min(y1, 224.0f);
        if (x1 > x0 && y1 > y0) {
            out.push_back({x0, y0, x1, y1, kind, 2});
        }
    }

    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InMatch(b) || Byte(b, kFighting) != 1) {
            return;
        }
        for (uint32_t side = 0; side < 2; side++) {
            const uint32_t half = side * kHalf, record = Side(side);
            if (Byte(b, record + 0x8F1) != 0) {
                for (uint32_t i = 0; i < 32; i++) {
                    if (const uint16_t at = Word(b, record + 0x900 + i * 2); at != 0) {
                        const uint32_t object = 0x108000u + static_cast<uint32_t>(static_cast<int16_t>(at));
                        if (object >= 0x100000 && object < 0x10FF00 && Byte(b, object + 0x28) != 0) {
                            PushBox(b, object, side, HitBox::Zone, out);
                        }
                    }
                }
            }
            for (uint32_t i = 0; i < 29; i++) {
                const uint32_t object = kObjects + half + i * 0x100;
                if (Byte(b, object + 0x28) == 0) {
                    continue;
                }
                const bool shot = Byte(b, object + 0x95) != 0, hurts = Byte(b, object + 0x96) != 0;
                if (shot || hurts) {
                    PushBox(b, object, side, shot && hurts ? HitBox::Body : hurts ? HitBox::Bullet : HitBox::Ground, out);
                }
            }
            for (uint32_t i = 0; i < 4; i++) {
                const uint32_t object = kShots + half + i * 0x100;
                if (Byte(b, object + 0x28) != 0 && Byte(b, object + 0x68) != 0) {
                    PushBox(b, object, side, HitBox::Shot, out);
                }
            }
            if (Byte(b, Player(side) + 0x28) != 0 && Byte(b, record + kSafe) == 0) {
                PushBox(b, Player(side), side, HitBox::Ship, out);
            }
        }
        // Those that test the player themselves, known by the routine of the step they are in
        for (uint32_t object = 0x100100; object < 0x107F00; object += 0x100) {
            const uint32_t step = Byte(b, object + 0x40), steps = Long(b, object + 0x44);
            if (Byte(b, object + 0x28) == 0 || step == 0 || step > 8 || steps < 0x400 || steps >= 0x300000 || (steps & 1u)) {
                continue;
            }
            const uint32_t routine = RomLong(b, steps + (step - 1) * 4);
            if (routine == kItemTask) {
                PushBox(b, object, Byte(b, object + 0x34) > 1 ? 1 : 0, HitBox::Pickup, out);
            } else if (routine == kSpecialTask) {
                PushBox(b, object, Byte(b, object + 0xA0) > 1 ? 1 : 0, HitBox::Bullet, out);
            }
        }
    }

    sports::Facts Facts() {
        sports::Facts f;
        for (const Opponent &o : kOpponents) {
            f.stages.emplace_back(o.name);
        }
        f.stageLabel = "Start at opponent";
        f.stageHelp = "A new Story Mode or Character Mode game starts against the opponent chosen, on the stage they are met on, "
                      "and goes on from there (Off: as the board). Use Begin at the stage above to jump straight there now.";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(0x015706, "opponent chosen", OpponentChosen);
                AddHook(0x020740, "computer plays", ComputerPlays);
            }
        };
        f.stage = CurrentOpponent;
        f.unseenTo = UnseenTo;
        f.aids = {{"endless_round", "Endless round", "Both sides' hearts come back at once, so a round goes on for as long as you like.",
                   EndlessRound},
                  {"endless_bombs", "Endless bombs", "A bomb used is given back to you.", EndlessBombs},
                  {"full_charge", "Full charge", "Your shot can always be charged to its highest level.", FullCharge},
                  {"opponent_still", "Opponent stands still",
                   "The computer leaves its controls alone: try out chains and attacks in peace.", OpponentStill}};
        f.playing = Playing;
        f.lives = Lives;
        f.round = Round;
        f.match = Match;
        f.givenToPerson = GivenToPerson;
        f.boxes = ReadBoxes;
        f.boxKinds = (1u << HitBox::Ship) | (1u << HitBox::Shot) | (1u << HitBox::Body) | (1u << HitBox::Bullet) |
                     (1u << HitBox::Ground) | (1u << HitBox::Zone) | (1u << HitBox::Pickup);
        f.boxNames = {
            {HitBox::Ship, "Players", "Where each player can be hit (none while they cannot be)."},
            {HitBox::Shot, "Shots", "Each player's shots, as the game tests them."},
            {HitBox::Body, "Enemies and attacks", "What hurts the player and can be shot: enemies, and attacks that can be sent back."},
            {HitBox::Bullet, "Attacks shots pass through", "What hurts the player and cannot be shot."},
            {HitBox::Ground, "Harmless targets", "What can be shot but does not hurt the player."},
            {HitBox::Zone, "Chain explosions", "Explosions, which set off whatever they touch."},
            {HitBox::Pickup, "Items", "Where an item is taken."}};
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        // ADK's own driver (Ver. 8.8.11): the commands after FC are in the table at M1 5EC0 (its pointer at 2E12)
        g.soundtrack = {Soundtrack::Driver::Adk, 0x5EC0, 0, 0, 0, 0xFF, 0};
        g.songs = GameSongs();
        g.cd = GameCdSoundtrack(); // (a custom soundtrack from the Neo Geo CD version's disc)
        return g;
    }();
    return game;
}

} // namespace neogecomp
