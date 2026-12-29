// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
//
// Another fighting game's stage behind a game's fighters, as that game shows it, its music too (the menu's Stage page), as
// cps2recomp's guest stages. The other game (the guest) is a board of its own run beside the game's, with that game's ROM
// set: brought unseen, on a thread, from its power on into a two-player match on the stage (as the model viewer's match is
// reached: runtime/model.h), then run a frame for each of the game's, its fighters standing where they bring its camera to
// the game's camera's place. Nothing of it is drawn but the stage; of the game, all but its own (NeoVideo::Stage).
//
// It is a picture and a sound, nothing more: the guest is no part of the game's state, and the game's board runs as it ever
// does (but for its stage's tune, sent to its sound program as a custom soundtrack's is). So save states, rewind, run-ahead,
// match replays and online play are as without it, and online each player has the stage of their own choice. A frame of
// the game run again runs none of the guest's.
//
// A game flashes for a super or a blow by what it does to its own stage: it takes it off for a few frames, the backdrop
// white or black, or makes all of its colours others. The other game's stage is given the same (guest.cpp, HostStage),
// told from the sprites and palettes alone, so no game has to say anything of it.
//
// What a game says of itself is Stages, in its Facts (runtime/fight.h): the same few facts let its fighters be shown on
// other games' stages, and its stages be shown in other games. The guests' facts are their own game.cpp, compiled a second
// time in a namespace of its own (one_game.h; CMakeLists.txt), so that a game is described once.
#pragma once

#include "game.h"

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace neogecomp {

namespace fight {
    struct Facts;
}

namespace guest {

// Where a game's camera is: the picture's left edge in the stage, and the ends it goes between; how far up it is from its
// lowest
struct Camera {
    int x = 0, left = 0, right = 0, up = 0;
};

struct Stages {
    // Whether a sprite is the stage's (by its number in the list and its palette): the stage's own people and things too,
    // not the fighters, what they throw, sparks, shadows, or the panel
    bool (*scenery)(int sprite, uint8_t palette) = nullptr;
    // Whether a sprite is one that is only for the stage it is on, and shown with no other game's: what a wet ground shows of
    // the fighters (none: nothing is)
    bool (*onlyThere)(int sprite, uint8_t palette) = nullptr;
    // Whether a sprite is the panel's (the life bars, the faces): over what of a stage is in front of the fighters
    bool (*panel)(int sprite, uint8_t palette) = nullptr;
    // Whether a sprite is a fighter's own: a guest's scenery after the first of them in the list is in front of them (none:
    // nothing is)
    bool (*fighter)(int sprite, uint8_t palette) = nullptr;
    void (*camera)(const Board &b, Camera &c) = nullptr;
    // Whether its stages go round and have no ends (what `camera` says of them is not looked at in its own fights)
    bool endless = false;
    // Each frame of a guest, before its game runs it: its fighters, and its camera where it does not only follow them, put
    // so that the picture's left edge goes to `x`, and the camera `up` pixels above its lowest
    void (*aim)(Board &b, int x, int up) = nullptr;
    // Whether a layer behind goes no further than the picture needs at the ends of the camera's way: beside the wide picture
    // the camera then goes all of its way, and the view to the ends of the stage with it, as in the game's own wide picture
    bool allTheWay = false;
    int floor = 200; // the line of the picture the fighters' feet are on, the camera at its lowest
    // The pieces of music it plays in a fight, not heard while another game's stage is shown with its own
    std::vector<uint16_t> tunes;
    // Whether a guest's round is under way, where the model viewer's is ready before it (none: it is then)
    bool (*begun)(const Board &b) = nullptr;
    // Whether the stage is on show (none: while Facts::fighting says so)
    bool (*shown)(const Board &b) = nullptr;
};

// Where to stand the fighters of a game whose camera follows only what nears its edges, for the picture's left edge to come
// to `x` from `camera`: the one nearer that side at the place (from the edge, `left` or `right`) where the camera begins to
// follow, the other a step nearer the middle
struct Stand {
    int one = 0, two = 0;
};
inline Stand StandFor(int camera, int x, int left, int right) {
    constexpr int kApart = 40;
    if (x < camera) {
        return {x + left, x + left + kApart};
    }
    if (x > camera) {
        return {x + right - kApart, x + right};
    }
    const int middle = x + (left + right) / 2;
    return {middle - kApart / 2, middle + kApart / 2};
}

// A game whose facts are in the program for its stages (the build's list, a file it writes: guests.inc)
struct Entry {
    const char *id;
    const Game &(*game)();
};
const std::vector<Entry> &Entries();

// The Stage page's rows, for a game that says its Stages (fight::MakeGame)
void Register(const fight::Facts &facts, Game &game);

// Where the guests' ROM sets are: one given by name (the launcher's --guest ID=PATH), and the folder to look in for the rest
void SetFor(const std::string &id, const std::string &path);
void SetsIn(const std::string &folder);

// Which of the guests' sets are there: looked for once both of those are said. Offered: whether the menu's rows have a
// choice to give (a game whose set is not there is left out, of the random ones too, and only the stages of the game chosen are there)
void Look();
bool Offered(const std::vector<int> &values, size_t feature, int choice);
// The feature that goes back to its first choice as `feature` is changed (the stage, with the game it is of), or SIZE_MAX
size_t ResetWith(size_t feature);

// Before each frame the game runs (fight.cpp's): the guest's frame begun, `fighting` whether the game's own stage is there
void BeforeFrame(Board &b, const std::vector<int> &values, bool fighting);
// The guest's sound of the frames run since the last asked, added to the game's
void MixSound(const Board &b, std::vector<int16_t> &into);

// (checks, neogecomp-headless --stage-check: the camera against where it was wanted, each frame a guest's stage is shown;
// and the guest waited for, where the game plays on until it is ready)
void Check(bool on);
bool Report(FILE *out);

} // namespace guest

// (what a guest's own game.cpp is compiled with in place of fight::MakeGame: its facts kept, no game made of them)
namespace fight {
    Game GuestFacts(const Facts &facts);
}

} // namespace neogecomp
