// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Kizuna Encounter: its facts for the training mode (runtime/fight.h).
//
// Where Kizuna Encounter keeps its fighters, their life, state and boxes, the clock and the camera: found in the game's
// own memory and code as it runs here. peon2's fbneo-training-mode (games/kizuna) gave the starting points, a
// description of where the two fighters' life and the clock are (no code taken); the rest was found in the game's code.
//
// The game's work RAM base (its a5) is 108000. Its objects are blocks of 100 bytes from 100000, the two fighters' at
// 108200 and 108400 (200 each): a block's first long is its routine and the 8 bytes at +10 its name ("FIGHTER1",
// "RELIEFP1" for the partner who waits; the first byte 0: the block is free). What it keeps:
//   108110           what the game is doing: "GAME" a fight, "SELECT" the select screens (How to play with them)
//   1088E8, 1088E9   each side a person's (FF), else the computer's
//   1088EC, 1088ED   each side's first fighter, and 1088EE, 1088EF the second: FF until chosen at the select screen
//   1088F2, 1088F6   the fighters' blocks (a long each, negative with no fight on); 1088FA, 1088FE those a person plays
//   10892A, 10892C   the clock: its seconds (BCD, counted while 99 or less, 00EDCE) and the frames left of the second, of
//                    the 1080E0 each has
//   10965A, 10965E   the camera: the screen's left edge and how far it has risen; 10966A, 10966C the zoom across and
//                    down (FF full size); 10966E, 109670 the place in the stage the zoom is about
//   10E50C, 10E50E   the objects whose boxes are to be tested this frame: how many, and the low word of each
//   10EE7A           at the order select: bits 0 and 1 set as each side has chosen who begins; bit 7 the selects are on
// In a fighter's block (and in any object's with boxes):
//   0C  bits 4 and 5 set once its attack has landed (it is tested no more); 0E bit 6 its body pushes nothing;
//   0F  bit 1 facing left, bit 2 upside down; 1C whose it is (1 and 2 a person's side 1 and 2, 4 and 8 a computer's; more
//       bits for what is no fighter: A0 the partners);
//   20, 21  what it is doing: 00 standing, walking, jumping, guarding and the like, 01 an attack, 02 a special one, 04
//       hit; 24 x, 28 its height, 2C how far towards the back of the stage; 30, 32 its size across and up (FF full);
//   72  how many boxes (the low three bits) and what they may meet; 74 where they are in the program, 6 bytes each: the
//       type, the strength, left, right, bottom and top from the object's place in steps of 4 pixels, signed, across as
//       for one facing right;
//   E2, E6  its controls and their history: 108956 and 108988 for player 1, 8 and 42 on for player 2, others of the computer's
//   7E  the type of the attack that has just hit it (0 none)
//   101 bit 1 it may act; 107 bit 5 reeling from an attack guarded; 10F what its state is: bit 7 in the air, bit 6
//       crouching, bit 5 hit, bit 4 guarding;
//   112 life (C0 full; its special moves' strongest come at 60 and under, 02D9D2), 114 as shown, 190 as last seen;
//   1B6, 14E, 17C   the partner's life, and as shown
// The game has no power gauge: what a fighter may do depends on its life alone.
#include "../../../runtime/fight.h"
#include "../../../runtime/native68k.h"
#include "songs.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>

namespace neogecomp {

namespace {
    constexpr uint32_t kUserMode = 0x10FDAF, kTask = 0x108110;
    constexpr uint32_t kFirst = 0x1088EC, kSecond = 0x1088EE, kBlocks = 0x1088F2, kPeoplesBlocks = 0x1088FA;
    constexpr uint32_t kClock = 0x10892A, kClockFrames = 0x10892C, kSecond60 = 0x1080E0;
    constexpr uint32_t kCameraX = 0x10965A, kCameraY = 0x10965E, kZoom = 0x10966A, kZoomX = 0x10966E, kZoomY = 0x109670;
    constexpr uint32_t kTestedCount = 0x10E50C, kTestedList = 0x10E50E, kOrderChosen = 0x10EE7A;
    // In a block
    constexpr uint32_t kName = 0x10, kSpent = 0x0C, kNoBody = 0x0E, kFlips = 0x0F, kSide = 0x1C, kDoing = 0x20;
    constexpr uint32_t kX = 0x24, kHeight = 0x28, kDepth = 0x2C, kSizeX = 0x30, kSizeY = 0x32, kBoxes = 0x72, kBoxList = 0x74, kStruck = 0x7E;
    constexpr uint32_t kMayAct = 0x101, kGuarded = 0x107, kStateIs = 0x10F;
    constexpr uint32_t kLife = 0x112, kLifeShown = 0x114, kLifeSeen = 0x190, kPartner = 0x1B6, kPartnerShown = 0x14E, kControls = 0xE2, kHistory = 0xE6;
    constexpr int kFull = 0xC0;
    // The routine that ends an object (0130E0)
    constexpr uint32_t kEndObject = 0x0130E0;
    // The line of the picture the stage's height 0 is on
    constexpr int kBottom = 240;

    uint32_t Long(const Board &b, uint32_t address) {
        return static_cast<uint32_t>(fight::Word(b, address) & 0xFFFF) << 16 | static_cast<uint32_t>(fight::Word(b, address + 2) & 0xFFFF);
    }
    void SetLong(Board &b, uint32_t address, uint32_t value) {
        fight::SetWord(b, address, static_cast<uint16_t>(value >> 16));
        fight::SetWord(b, address + 2, static_cast<uint16_t>(value));
    }
    uint32_t Block(int player) {
        return 0x108200u + 0x200u * static_cast<uint32_t>(player);
    }
    bool Named(const Board &b, uint32_t at, const char *name) {
        return std::memcmp(&b.ram[at & 0xFFFF], name, std::strlen(name)) == 0;
    }
    // (the program as the 68000 sees it: its first MB at 000000, its second at 200000)
    uint8_t ProgramByte(const Board &b, uint32_t address) {
        if (address >= 0x200000) {
            address -= 0x100000;
        }
        return address < b.program.size() ? b.program[address] : 0;
    }

    bool Fighting(const Board &b) {
        if (fight::Byte(b, kUserMode) != 2 || !Named(b, kTask, "GAME") || !fight::GameRunning(b, Block(0))) {
            return false;
        }
        return Long(b, kBlocks) == Block(0) && Long(b, kBlocks + 4) == Block(1) && Named(b, Block(0) + kName, "FIGHTER1") &&
               Named(b, Block(1) + kName, "FIGHTER2");
    }
    // (the select screens have their own FF for a fighter not chosen yet only once they are on: How to play comes before)
    bool Selecting(const Board &b) {
        return fight::Byte(b, kUserMode) == 2 && Named(b, kTask, "SELECT") && (fight::Byte(b, kOrderChosen) & 0x80);
    }
    bool TeamChosen(const Board &b, int p) {
        return fight::Byte(b, kFirst + static_cast<uint32_t>(p)) != 0xFF && fight::Byte(b, kSecond + static_cast<uint32_t>(p)) != 0xFF;
    }

    fight::Act ActOf(const Board &b, int p) {
        const uint32_t at = Block(p);
        const uint8_t kind = fight::Byte(b, at + kDoing), state = fight::Byte(b, at + kDoing + 1), is = fight::Byte(b, at + kStateIs);
        // (hit, falling, lying down and getting up)
        if (is & 0x20) {
            return fight::Act::Hit;
        }
        if (fight::Byte(b, at + kMayAct) & 2) {
            return fight::Act::Free;
        }
        if (kind == 4) {
            return fight::Act::Hit;
        }
        if (kind != 0) {
            return fight::Act::Busy;
        }
        // (a guard raised against an attack still to come can be left at any moment: free until one is guarded)
        if (is & 0x10) {
            return (fight::Byte(b, at + kGuarded) & 0x20) ? fight::Act::Guard : fight::Act::Free;
        }
        // (the jumps, 13 to 17, 19 and 1A, and the hops 1E to 20: an attack can be begun from them. The rest is the
        // dodges, 1C and 1D, the change of partners, 22 and 2A, and the poses before and after a fight)
        return (state >= 0x13 && state <= 0x1A) || (state >= 0x1E && state <= 0x20) ? fight::Act::Free : fight::Act::Busy;
    }

    // The boxes the game tests this frame, as its own test (0208E4) takes them: each object of its list against each other
    // one of the other side, no further apart than 8 in depth. An attack (types 10 and up) meets a body's types but 1 and
    // 3; 33 meets nothing. 27 feels for a body to take hold of, types 1 and 5 alone: every fighter free to act has it out
    // in every frame, and a direction and C throws where it met one in the frame before (so it is no throw tried, and is
    // left out: drawn, or taken for an attack, it would be there all the time). Two bodies' first boxes push each other
    // away
    void Boxes(const Board &b, std::vector<HitBox> &out) {
        const int count = std::min(fight::Word(b, kTestedCount) & 0xFFFF, 128);
        // (the list is emptied as it is tested: after the frame, what it held then is there still, the fighters first)
        const int total = count ? count : 2;
        for (int n = 0; n < total; n++) {
            const uint32_t at = count ? 0x100000u + static_cast<uint32_t>(fight::Word(b, kTestedList + 2u * static_cast<uint32_t>(n)) & 0xFFFF) : Block(n);
            const int boxes = fight::Word(b, at + kBoxes) & 7;
            const uint32_t list = Long(b, at + kBoxList);
            if (at >= 0x10F000 || !boxes || list + 6u * static_cast<uint32_t>(boxes) > 0x300000 || fight::Byte(b, at + kName) == 0) {
                continue;
            }
            const int side = fight::Word(b, at + kSide) & 0xF;
            const int owner = (side & 5) ? 0 : 1;
            const bool fighter = at == Block(owner);
            const uint32_t other = Block(1 - owner);
            if (!fighter && std::abs(fight::Word(b, at + kDepth) - fight::Word(b, other + kDepth)) >= 8) {
                continue;
            }
            const uint8_t flips = fight::Byte(b, at + kFlips), what = fight::Byte(b, at + kBoxes + 1);
            const bool spent = (fight::Byte(b, at + kSpent) & 0x30) != 0, struck = fight::Byte(b, at + kStruck) != 0;
            const int sizeX = fight::Byte(b, at + kSizeX) + 1, sizeY = fight::Byte(b, at + kSizeY) + 1;
            const int x = fight::Word(b, at + kX) - fight::Word(b, kCameraX);
            const int y = kBottom + fight::Word(b, kCameraY) - fight::Word(b, at + kHeight) - (fight::Word(b, at + kDepth) >> 1);
            for (int i = 0; i < boxes; i++) {
                const uint32_t one = list + 6u * static_cast<uint32_t>(i);
                const uint8_t type = ProgramByte(b, one);
                auto part = [&](uint32_t k, int size) { return (static_cast<int8_t>(ProgramByte(b, one + k)) * 4 * size) >> 8; };
                int x0 = part(2, sizeX), x1 = part(3, sizeX), y0 = part(4, sizeY), y1 = part(5, sizeY);
                if (flips & 2) {
                    const int t = x0;
                    x0 = -x1, x1 = -t;
                }
                if (flips & 4) {
                    const int t = y0;
                    y0 = -y1, y1 = -t;
                }
                auto add = [&](HitBox::Kind kind) {
                    if (x1 <= x0 || y1 <= y0) {
                        return;
                    }
                    HitBox box{static_cast<float>(x + x0), static_cast<float>(y - y1), static_cast<float>(x + x1 + 1), static_cast<float>(y - y0 + 1), kind};
                    box.owner = static_cast<uint8_t>(owner);
                    out.push_back(box);
                };
                if (type >= 0x10) {
                    if (spent || type == 0x33 || type == 0x27) {
                        continue;
                    }
                    add(fighter ? HitBox::Attack : HitBox::ShotAttack);
                    // (72 bit 3: another such attack can meet it)
                    if (!fighter && (what & 8)) {
                        add(HitBox::ShotHurt);
                    }
                    continue;
                }
                if (fighter && i == 0 && !(fight::Byte(b, at + kNoBody) & 0x40)) {
                    add(HitBox::Push);
                }
                // (just hit, or 0E bit 7, nothing more meets it)
                if (struck || type == 3 || (fight::Byte(b, at + kNoBody) & 0x80)) {
                    continue;
                }
                if (type != 1) {
                    add(fighter ? HitBox::Hurt : HitBox::ShotHurt);
                }
                if (fighter && (type == 1 || type == 5) && !(fight::Byte(b, at + kStateIs) & 0x20)) {
                    add(HitBox::Throwable);
                }
            }
        }
    }

    fight::Facts Facts() {
        fight::Facts f;
        // (Start training: How to play, then the team select, on 3328 frames after both players joined, nothing pressed, and lit by these)
        f.selectAfterJoin = 3350;
        f.selecting = Selecting;
        f.chosen = TeamChosen;
        // (then the order select, who of the two begins: both sides at once)
        f.laterBegun = [](const Board &b) { return TeamChosen(b, 0) && TeamChosen(b, 1); };
        f.laterChosen = [](const Board &b, int p) { return ((fight::Byte(b, kOrderChosen) >> p) & 1) != 0; };
        f.fighting = Fighting;
        // (a match is a single round: it is over as one of the four fighters is out)
        f.round = [](const Board &) { return 1; };
        f.roundIsMatch = true;
        f.screenX = [](const Board &b, int p) { return fight::Word(b, Block(p) + kX) - fight::Word(b, kCameraX); };
        f.airborne = [](const Board &b, int p) { return fight::Word(b, Block(p) + kHeight) > 0; };
        f.facingRight = [](const Board &b, int p) { return (fight::Byte(b, Block(p) + kFlips) & 2) == 0; };
        f.life = [](const Board &b, int p) { return std::max(0, fight::Word(b, Block(p) + kLife)); };
        // (made whole, the partner who waits is too, or a change would bring back what the other took)
        f.setLife = [](Board &b, int p, int life) {
            const uint32_t at = Block(p);
            for (uint32_t one : {kLife, kLifeShown, kLifeSeen}) {
                fight::SetWord(b, at + one, static_cast<uint16_t>(life));
            }
            if (life >= kFull) {
                fight::SetWord(b, at + kPartner, kFull);
                fight::SetWord(b, at + kPartnerShown, kFull);
            }
        };
        f.lifeFull = kFull;
        f.clockValue = [](const Board &b) { return fight::Byte(b, kClock) << 8 | (fight::Word(b, kClockFrames) & 0xFF); };
        // (the second never runs out: its frames set again before they are gone. Over 99 is a clock that stands still)
        f.holdClock = [](Board &b) {
            const int seconds = fight::Byte(b, kClock), frames = fight::Word(b, kClockFrames);
            if (seconds > 0 && seconds <= 0x99) {
                if (seconds < 0x99 && frames > 0) {
                    fight::SetByte(b, kClock, 0x99);
                }
                if (frames > 0 && frames <= 2) {
                    fight::SetWord(b, kClockFrames, static_cast<uint16_t>(fight::Word(b, kSecond60)));
                }
            }
        };
        f.act = ActOf;
        // (a side the computer plays has an object of its own, "AI P1" or "AI P2", that writes the side's controls: it is
        // ended as the game ends an object. The side's other objects (the fighter, the one that reads its controls, "COMND
        // P", its partner and its shadow) are made a person's, the computer's bit of whose they are changed for the
        // person's, and the fighter pointed at the person's controls (its E2) and their history (its E6), which 1088FA and
        // 1088FE have the game turn round by the way the fighter faces. 1088E8 is left as it is: set, the game takes it for
        // a challenger who joins)
        f.givenToPerson = [](Board &b, int p) {
            const int person = 1 << p, computer = 4 << p;
            for (uint32_t at = 0x100000; at < 0x108600; at += 0x100) {
                const int side = fight::Word(b, at + kSide);
                if ((side & 0xF) != computer) {
                    continue;
                }
                if (Named(b, at + kName, "AI P")) {
                    SetLong(b, at, kEndObject);
                } else if (Named(b, at + kName, "FIGHTER") || Named(b, at + kName, "COMND P") || Named(b, at + kName, "RELIEFP") ||
                           Named(b, at + kName, "SHADOW")) {
                    fight::SetWord(b, at + kSide, static_cast<uint16_t>((side & ~0xF) | person));
                    if (at == Block(p)) {
                        SetLong(b, at + kControls, 0x108956u + 8u * static_cast<uint32_t>(p));
                        SetLong(b, at + kHistory, 0x108988u + 0x42u * static_cast<uint32_t>(p));
                        SetLong(b, kPeoplesBlocks + 4u * static_cast<uint32_t>(p), at);
                    }
                }
            }
        };
        f.boxes = Boxes;
        f.boxKinds = 1u << HitBox::Hurt | 1u << HitBox::Attack | 1u << HitBox::Push | 1u << HitBox::Throwable |
                     1u << HitBox::ShotHurt | 1u << HitBox::ShotAttack;
        // (the picture zooms out as the fighters part: a place's distance from 10966E and 109670 shrunk (015004, 0150CC))
        f.zoom = [](const Board &b, fight::Facts::Zoom &z) {
            const int across = fight::Byte(b, kZoom), down = fight::Byte(b, kZoom + 2);
            if (across == 0xFF && down == 0xFF) {
                return false;
            }
            z.scale = static_cast<float>(across + 1) / 256.0f;
            z.scaleY = static_cast<float>(down + 1) / 256.0f;
            z.x = static_cast<float>(fight::Word(b, kZoomX) - fight::Word(b, kCameraX));
            z.y = static_cast<float>(kBottom + fight::Word(b, kCameraY) - fight::Word(b, kZoomY));
            return true;
        };
        // (the game's one box test, after every object has run)
        // The skyline, buildings and floor have independent scroll
        // rates. Their tile lists remain resident as the fighters zoom.
        f.stageColumns = [](Board &b) {
            auto &video = b.video;
            const auto &v = video.s.vram;
            std::fill_n(video.sceneOffset, 381, 0);
            video.shiftedScene = false;
            const int zoom = fight::Byte(b, kZoom) + 1;
            const int origin = -fight::Word(b, 0x109672) * zoom / 256;
            if (640 * zoom / 256 >= NeoVideo::kWideWidth) {
                video.viewLeft = std::clamp(-NeoVideo::kMargin, origin, origin + 640 * zoom / 256 - NeoVideo::kWideWidth);
            }
            auto plane = [&](int first, int count, bool round) {
                for (int n = first; n < first + count; ++n) {
                    const int pos = v[0x8200 + n], rows = pos & 63;
                    if (!rows || (pos & 64)) {
                        continue;
                    }
                    const int x = ((v[0x8400 + n] >> 7) + 128) % 512 - 128;
                    const int scale = (v[0x8000 + n] & 255) + 1;
                    const int left = x - (n - first) * scale / 16;
                    const int span = count * scale / 16;
                    const int start = round || span < NeoVideo::kWideWidth ? left :
                        std::clamp(left, video.viewLeft + NeoVideo::kWideWidth - span, video.viewLeft);
                    video.sceneOffset[n] = start - left;
                    video.shiftedScene |= start != left;
                    video.layers.push_back({first, count, start, (512 - (pos >> 7)) & 511, rows, scale, scale - 1});
                    if (round) {
                        for (int x2 : {start - span, start + span}) {
                            video.layers.push_back({first, count, x2, (512 - (pos >> 7)) & 511, rows, scale, scale - 1, true});
                        }
                    }
                    break;
                }
            };
            // (the stage's pieces, as the game's drawing of them goes through them (016BF2): 109688 how many, then where each
            // is; in one, +5E its first sprite, +54 its columns but one, and bit 1 of +53 where it goes round the screen)
            const int pieces = std::clamp(fight::Word(b, 0x109688), 0, 16);
            for (int i = 0; i < pieces; ++i) {
                const uint32_t at = 0x100000u | (fight::Word(b, 0x10968A + 2u * static_cast<uint32_t>(i)) & 0xFFFF);
                const int first = fight::Word(b, at + 0x5E) + 1, count = fight::Byte(b, at + 0x54) + 1;
                if (first >= 1 && first + count <= 381) {
                    plane(first, count, (fight::Byte(b, at + 0x53) & 2) != 0);
                }
            }
            std::sort(video.layers.begin(), video.layers.end(), [](const auto &one, const auto &other) { return one.first < other.first; });
        };
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(0x02B7AC, "wide left wall", [](M68K &c) {
                    const auto &b = static_cast<Board &>(c.bus);
                    if (fight::WideArena(b)) {
                        const int margin = NeoVideo::kMargin * 256 / (fight::Byte(b, kZoom) + 1);
                        c.d[1] -= std::clamp(static_cast<int>(c.d[1]), 0, margin);
                    }
                    return false;
                });
                AddHook(0x02B7E2, "wide right wall", [](M68K &c) {
                    const auto &b = static_cast<Board &>(c.bus);
                    if (fight::WideArena(b)) {
                        const int margin = NeoVideo::kMargin * 256 / (fight::Byte(b, kZoom) + 1);
                        c.d[1] += std::clamp(fight::Word(b, 0x10967C) - static_cast<int>(c.d[1]), 0, margin);
                    }
                    return false;
                });
                AddHook(0x0208E4, "boxes tested", fight::BoxesTested);
            }
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = fight::MakeGame(Facts());
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0x2E6C, 0x20, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x18 | 1u << 0x19 | 1u << 0x1A | 1u << 0x1B | 1u << 0x1C | 1u << 0x1D | 1u << 0x1E;
        g.soundtrack.twoParamCmds = 1u << 0x14 | 1u << 0x15; // (a bank's command and its voice, both)
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
