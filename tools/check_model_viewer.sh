#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
# The model viewer (runtime/model.h): each character reached and run through every animation it has, one after another,
# until the list comes round to its first; then an animation saved whole. It fails if the round is lost on the way (the
# game began again), if the list never comes round, if an animation has nothing drawn, or if nothing is saved.
# The headless runner's build (cmake -DGAME=<id>, target neogecomp-headless), four at a time (JOBS=n: n).
#   tools/check_model_viewer.sh ROMS HEADLESS [CHARACTERS [FRAMES]]
# (CHARACTERS: how many the game has, 14, Garou's; FRAMES: where a run is given up, 60000. It ends by itself once the
# list has come round, so that a short list takes no longer for it; FIRST=n: from character n on)
cd "$(dirname "$0")/.." || exit 1
ROMS=${1:?usage: tools/check_model_viewer.sh ROMS HEADLESS [CHARACTERS [FRAMES]]}
RUN=${2:?usage: tools/check_model_viewer.sh ROMS HEADLESS [CHARACTERS [FRAMES]]}
[ -x "$RUN" ] || { echo "check_model_viewer.sh: no program at $RUN"; exit 2; }
COUNT=${3:-14}
FRAMES=${4:-60000}
FIRST=${FIRST:-0}
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
one() {
    # (the command 1 is the viewer's Start; the save is asked for by the viewer itself, in an animation with something
    # drawn, once the list has come round: runtime/model.cpp's Report. What it says of the save goes to a file of its own:
    # in one with the rest it cut a line of it in two)
    NEOGECOMP_REPORT_MODEL=1 "$RUN" --roms "$ROMS" --command 0:1 --saves "$out/$1" --frames "$FRAMES" \
        --feature model_character="$1" --feature model_background="$1" --feature model_all=1 > "$out/$1.log" 2> "$out/$1.err"
}
bad=0
# What a character's run said, once it is over
say() {
    log="$out/$1.log"
    # (an animation shown for more than two frames with nothing drawn in any: an effect may have a frame with nothing)
    said=$(awk '/^model: [A-Z][0-9]/{n++; if ($3 > 2 && $4 >= $3) {empty++; names = names " " $2}} END {print n + 0, empty + 0 names}' "$log")
    count=${said%% *} rest=${said#* }
    empty=${rest%% *}
    saved=$(ls "$out/$1/exports" 2>/dev/null | wc -l | tr -d ' ')
    why=
    lost=$(sed -n 's/^model: lost/lost/p' "$log")
    if [ -n "$lost" ]; then
        why="the round $lost, after $(awk '/^model: [A-Z][0-9]/{last = $2} END {print last}' "$log")"
    elif ! grep -q '^model: round' "$log"; then
        why="the list did not come round in $FRAMES frames"
    fi
    [ "$count" -ge 10 ] || why="$why; few animations"
    [ "$empty" -le 1 ] || why="$why; nothing drawn in:${rest#"$empty"}"
    { grep -q 'viewer: SAVED' "$out/$1.err" && [ "$saved" = 1 ]; } || why="$why; not saved"
    if [ -z "$why" ]; then
        echo "character $1: ok ($count animations)"
    else
        echo "character $1: FAIL ($count animations: ${why#; })"; bad=1
    fi
}
c=$FIRST
while [ "$c" -lt "$COUNT" ]; do
    n=0 these=
    while [ "$n" -lt "${JOBS:-4}" ] && [ "$c" -lt "$COUNT" ]; do
        one "$c" & these="$these $c" c=$((c + 1)) n=$((n + 1))
    done
    wait
    for t in $these; do say "$t"; done
done
exit $bad
