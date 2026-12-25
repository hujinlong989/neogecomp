// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// SNK vs. Capcom: SVC Chaos Plus: its facts are those of the game it is made from (games/svc/src), whose work RAM it
// keeps and whose code is where it was.
// (it is at its select screen 2 frames later)
#define NEOGECOMP_SELECT_AFTER_JOIN 662
// (its program is without the 1 MB that comes before SVC's banks)
#define NEOGECOMP_BANKS_SOONER 0x100000

#include "../../svc/src/game.cpp"
