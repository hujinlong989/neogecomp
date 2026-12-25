#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#
# Other games' stages in a game (runtime/guest.h): the game run from the power on into a match on one of its own stages,
# then played with made-up controls with each stage asked for shown, in the board's picture and in widescreen. Each must be
# there, its camera going where the game's goes (--stage-check), and the game's own state must be, frame by frame, what it is
# without it (with Stage music on This game's: a tune not sent to the sound program is a difference of the sound's).
#
#   tools/check_guest_stages.sh HEADLESS ROMS OUT STAGE...
#     HEADLESS  the game's neogecomp-headless      ROMS  the folder of the ROM sets, the guests' too
#     OUT       a folder for the pictures          STAGE as the settings file has it: kof97-1, garou-0
set -u
[ $# -ge 4 ] || { sed -n '5,13p' "$0"; exit 2; }
headless=$1 roms=$2 out=$3
shift 3
mkdir -p "$out" || exit 2
run() { "$headless" --rom "$roms" --cpu interpreter --z80 interpreter "$@"; }
match() { run --features --training "$@" --match "${CHARACTER:-1}:${STAGE_OF_ITS_OWN:-0}:$out/match.st" --frames 12000 >"$out/match.log" 2>&1; }
match --feature select_time=2 # (training holds the select screen's clock, which some games' matches wait for)
if grep -q '^no feature select_time' "$out/match.log"; then match; fi
from=$(sed -n 's/^match: \([0-9]*\) .*/\1/p' "$out/match.log")
[ -n "$from" ] || { echo "no match: see $out/match.log"; exit 1; }
bad=0
for wide in 0 1; do
    play() { run --load-state "$out/match.st" --frames 900 --auto 7 --feature widescreen=$wide "$@"; }
    play --state-log "$out/own.hash" >"$out/own.log" 2>&1
    for stage in "$@"; do
        name=$out/$stage-$wide
        play --stage "$stage" --stage-check --feature guest_stage_music=1 --state-log "$name.hash" \
            --shot $((from + 300)):"$name-1.png" --shot $((from + 850)):"$name-2.png" >"$name.log" 2>&1
        good=$?
        said=$(grep '^stage check' "$name.log")
        if [ $good -ne 0 ]; then
            echo "$stage, widescreen $wide: BAD: ${said:-$(tail -1 "$name.log")}"
            bad=1
        elif ! cmp -s "$out/own.hash" "$name.hash"; then
            echo "$stage, widescreen $wide: BAD: the game's state is not what it is on its own stage"
            bad=1
        else
            echo "$stage, widescreen $wide: good"
        fi
        rm -f "$name.hash"
    done
done
exit $bad
