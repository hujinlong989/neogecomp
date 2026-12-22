// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Over Top: no mode of its own yet (no training mode), only what the toolkit gives every game (runtime/arcade.h).
#include "../../../runtime/arcade.h"
#include "songs.h"

namespace neogecomp {

const Game &ThisGame() {
    static const Game game = [] {
        Game g = arcade::PlainGame();
        g.soundtrack = {Soundtrack::Driver::Adk, 0x86D6, 0, 0, 0, 0xFF, 0};
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
