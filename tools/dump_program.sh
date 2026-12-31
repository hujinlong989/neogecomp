#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
# The images tools/m68k/recomp.py reads, in work/<game>, where they are not there yet: the program's first MB and the BIOS, as the
# board loads them, and the program's second MB (program_bank.bin) or a larger one's banks (program_banks.bin) where the game was
# seen to run code there (work/<game>/entries.txt). Written by a build with no translated code, as the code there may be of an
# older translator.
#   tools/dump_program.sh GAME ROMS      (from the repository's root)
set -e
GAME=$1
ROMS=$2
W=work/$GAME
seen() {
    grep -qi "^$1\$" $W/entries.txt 2>/dev/null
}
if [ -f $W/program.bin ] && [ -f $W/bios.bin ] && { [ -f $W/program_bank.bin ] || ! seen '2[0-9a-f]\{5\}'; } &&
    { [ -f $W/program_banks.bin ] || ! seen '[1-8]2[0-9a-f]\{5\}'; }; then
    exit 0
fi
mkdir -p build/none $W
cmake -S . -B build/dump-$GAME -G Ninja -DGAME=$GAME -DCMAKE_BUILD_TYPE=Release -DWORK_DIR="$PWD/build/none" >/dev/null
ninja -C build/dump-$GAME neogecomp-headless >/dev/null
./build/dump-$GAME/neogecomp-headless --roms "$ROMS" --dump-program $W/program.bin --dump-bios $W/bios.bin
