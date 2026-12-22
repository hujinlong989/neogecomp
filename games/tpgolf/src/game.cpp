// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Top Player's Golf: no mode of its own yet (no training mode), only what the toolkit gives every game (runtime/arcade.h).
#include "../../../runtime/arcade.h"
#include "songs.h"

namespace neogecomp {

const Game &ThisGame() {
    static const Game game = [] {
        Game g = arcade::PlainGame();
        g.soundtrack = {Soundtrack::Driver::SnkTable, 0xC848, 0x00, 0, 0, 0x20, 0x0A};
        // (the driver takes the byte after each of these as a voice's or a sound's number or a setting, not as music)
        g.soundtrack.paramCmds = 1u << 0x0E | 1u << 0x14 | 1u << 0x18 | 1u << 0x19;
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
