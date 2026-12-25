// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// The King of Fighters 2002 Magic Plus II: its facts are those of the game it is made from (games/kof2002/src), whose work RAM it
// keeps and whose code is where it was.
// Its select screen has the characters the board leaves out in the arcade's own grid, which runs on over the home console's
// (0B9030): the hooks that choose a grid always give it that one, and it has no Secret characters switch.

#define NEOGECOMP_ALWAYS_SECRET
#include "places.h"
#include "../../kof2002/src/game.cpp"
