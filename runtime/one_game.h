// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
//
// The headers several games' facts are made with (the KOF engine's, Fatal Fury's...) keep one game's places: "the game's:
// one a program". A program that shows another game's stage (runtime/guest.h) has that game's facts too, made with the same
// headers: so what they define is in a namespace of the game's own, seen as if it were not there (an inline one), and
// each game's is another.
#pragma once

#ifndef NEOGECOMP_ONE_GAME
#define NEOGECOMP_ONE_GAME of_this_game // (a guest's: guest_<id>, CMakeLists.txt)
#endif
