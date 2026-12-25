#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
# Where the translator finds a game's hooks, as recomp.py's options: the game's own sources, and for a hack that takes in
# the sources of the game it is made from (#include "../../<game>/src/game.cpp"), those too, with the hack's list of places
#   tools/hook_sources.sh GAME      (from the repository's root)
own=games/$1/src
base=$(sed -n 's|^#include "../../\([a-z0-9]*\)/src/game.cpp"$|\1|p' "$own/game.cpp" 2>/dev/null)
printf '%s' "--hook-sources $own${base:+:games/$base/src}"
[ ! -f "$own/places.h" ] || printf '%s' " --places $own/places.h"
