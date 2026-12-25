// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// What the run-and-gun games share (runtime/runngun.cpp): free play, Start at stage + Straight to the boss or the
// stage's checkpoints (and Begin at the stage), the loadout (first weapon, infinite ammo, a vehicle on call), Hit boxes with customisable colours (runtime/hit_boxes.h), the Cheats page (infinite health /
// invincibility, infinite lives, infinite bombs, infinite time), and Score attack (one player, one credit, no continues,
// no cheats, best score saved beside settings.ini). Made from each game's facts (Facts below); no game's addresses live
// here.
#pragma once

#include "game.h"

#include <cstdint>
#include <string>
#include <vector>

namespace neogecomp::runngun {

struct Facts {
    // Stage names in order (shown under Start at stage after "Off", 0-based)
    std::vector<std::string> stages;
    // Called when the board starts (puts the game's hooks on its 68000, e.g. stage selection)
    void (*start)(Board &b) = nullptr;
    // Stage currently played (0 = first), or -1 when not in a stage
    int (*stage)(const Board &b) = nullptr;
    // True while actively playing a stage (not title, select, or game over)
    bool (*inStage)(const Board &b) = nullptr;
    // True while a player's game is under way (from mode/character select through gameplay; false at title and game over)
    bool (*inGame)(const Board &b) = nullptr;
    // True once a stage's boss encounter has begun (for Straight to the boss)
    bool (*bossOn)(const Board &b) = nullptr;
    // Places further into a stage, instead of bossOn (Start in the stage at: "Beginning" and these, the boss's the last),
    // as many for every stage; and whether the stage being played has got to one (0-based). The game's hooks bring it
    // there while SkippingTo(b) says which
    std::vector<std::string> points;
    bool (*atPoint)(const Board &b, int point) = nullptr;
    // Controls while running unseen from power-on:
    //   stage >= 0 : Begin at the stage (run to `stage`, and if `toBoss` is true, continue protected until `bossOn(b)`)
    //   stage == -1: Score attack (insert one credit, press Start, hand control to player 1 at mode/character select)
    // Returns -1 once the target point is reached.
    int (*unseenTo)(Board &b, int stage, bool toBoss) = nullptr;
    // Cheats (called before each frame when not in Score attack; `invincible` receives on/off so native flags clear)
    void (*invincible)(Board &b, bool on) = nullptr;
    void (*infiniteHealth)(Board &b) = nullptr;
    void (*infiniteLives)(Board &b) = nullptr;
    void (*infiniteBombs)(Board &b) = nullptr;
    void (*infiniteTime)(Board &b) = nullptr;
    // Loadout: the special weapons by name, in the game's order (StartWeapon(b) for the hook that begins a life), their
    // ammunition kept full, and the game's vehicle (by name) brought to a player who asks, by asks(b, side) (the
    // frame the button goes down, from work RAM so that rollback and replays have it too)
    std::vector<std::string> weapons;
    void (*infiniteAmmo)(Board &b) = nullptr;
    const char *vehicle = nullptr;
    const char *vehicleButton = nullptr;
    bool (*asks)(const Board &b, int side) = nullptr;
    void (*callVehicle)(Board &b, int side) = nullptr;
    // Hit boxes (all kinds the game reports, with bitmask `boxKinds` of 1u << HitBox::Kind)
    void (*boxes)(const Board &b, std::vector<HitBox> &out) = nullptr;
    unsigned boxKinds = 0;
    // The game's hooks shoot the way Aim(b, side) says while the player goes another (offers Twin stick)
    bool twinStick = false;
    // Score attack: player 1's score as shown on screen (decimal)
    uint32_t (*score)(const Board &b) = nullptr;
    // Widescreen (offered when set): what a frame of a stage needs of it, or false for the board's own picture
    // (arcade::Widescreen, runtime/arcade.h)
    bool (*scenery)(Board &b) = nullptr;
};

Game MakeGame(const Facts &facts);

// Queryable from a game's CPU hooks (games/<id>/src):
//   TargetStage(b)  : 0-based stage chosen by Start at stage (or Begin at the stage), or -1 when Off or in Score attack
//   InScoreAttack(b): true while a Score attack run is active
//   Protected(b)    : true while the player should be kept out of harm (Invincibility on, or running unseen to boss)
int TargetStage(const Board &b);
bool InScoreAttack(const Board &b);
bool Protected(const Board &b);
//   SkippingTo(b)   : the place (Facts::points, 0-based) the stage is being run on to, unseen, or -1
//   PointAhead(b)   : true while that goes on, and before a stage that is to be run on to one has begun
//   StartWeapon(b)  : the weapon a life begins with (Facts::weapons, 0-based), or -1 for the game's own
int SkippingTo(const Board &b);
bool PointAhead(const Board &b);
int StartWeapon(const Board &b);
//   AimShoots(...)  : called where the game reads a player's pad, with the bytes it is about to read (the pad the frame
//                     before and now) and the buttons it last took as held: takes the second stick's way for the frame
//                     (Aim), and while there is one taps Shot, as fast as the games fire. `grenade`: the button that
//                     throws one, pressed for the player once a burst is over (`shooting`: the player is in one)
//   Aim(b, side)    : the way `side` (0, 1) aims, 0 for none or 1 to 8 clockwise from up
void AimShoots(Board &b, int side, uint8_t &before, uint8_t &now, uint8_t taken, uint8_t grenade, bool shooting);
uint32_t Aim(const Board &b, int side);
// The place chosen in Start in the stage at (Facts::points, 0-based), or -1: for a game that sets a stage up at the place
// itself, as it begins (games/mslug3)
int ChosenPoint(const Board &b);

// Work RAM helpers (big-endian, as the 68000 keeps it)
inline uint8_t Byte(const Board &b, uint32_t address) {
    return b.ram[address & 0xFFFF];
}
inline void SetByte(Board &b, uint32_t address, uint8_t value) {
    b.ram[address & 0xFFFF] = value;
}
inline uint16_t Word(const Board &b, uint32_t address) {
    const uint32_t a = address & 0xFFFE;
    return static_cast<uint16_t>(b.ram[a] << 8 | b.ram[a + 1]);
}
inline void SetWord(Board &b, uint32_t address, uint16_t value) {
    const uint32_t a = address & 0xFFFE;
    b.ram[a] = static_cast<uint8_t>(value >> 8);
    b.ram[a + 1] = static_cast<uint8_t>(value);
}
inline int16_t SWord(const Board &b, uint32_t address) {
    return static_cast<int16_t>(Word(b, address));
}
inline uint32_t Long(const Board &b, uint32_t address) {
    const uint32_t a = address & 0xFFFE;
    return static_cast<uint32_t>(b.ram[a]) << 24 | static_cast<uint32_t>(b.ram[a + 1]) << 16 |
           static_cast<uint32_t>(b.ram[a + 2]) << 8 | b.ram[a + 3];
}
inline uint32_t FromBcd(uint32_t bcd) {
    uint32_t value = 0;
    for (int shift = 28; shift >= 0; shift -= 4) {
        value = value * 10 + ((bcd >> shift) & 0xF);
    }
    return value;
}

} // namespace neogecomp::runngun
