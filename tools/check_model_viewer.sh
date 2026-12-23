#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
# The model viewer (runtime/model.h): each character reached, going through its animations with something drawn, and an
# animation saved whole. The headless runner's build (cmake -DGAME=<id>, target neogecomp-headless), four at a time (JOBS=n: n).
#   tools/check_model_viewer.sh ROMS HEADLESS [CHARACTERS [FRAMES]]
# (CHARACTERS: how many the game has, 14, Garou's; FRAMES: how far each is run, 5000: more for a game whose way to its
# round is longer, KOF '97's How to play)
cd "$(dirname "$0")/.." || exit 1
ROMS=${1:?usage: tools/check_model_viewer.sh ROMS HEADLESS [CHARACTERS [FRAMES]]}
RUN=${2:?usage: tools/check_model_viewer.sh ROMS HEADLESS [CHARACTERS [FRAMES]]}
COUNT=${3:-14}
FRAMES=${4:-5000}
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
one() {
    # (the command 1 is the viewer's Start and 5 its Save animation: runtime/model.cpp's, after Start training)
    NEOGECOMP_REPORT_MODEL=1 "$RUN" --roms "$ROMS" --command 0:1 --command $((FRAMES - 400)):5 --saves "$out/$1" --frames "$FRAMES" \
        --feature model_character="$1" --feature model_background="$1" --feature model_all=1 > "$out/$1.log" 2>&1
}
c=0
while [ "$c" -lt "$COUNT" ]; do
    n=0
    while [ "$n" -lt "${JOBS:-4}" ] && [ "$c" -lt "$COUNT" ]; do
        one "$c" & c=$((c + 1)); n=$((n + 1))
    done
    wait
done
bad=0 c=0
while [ "$c" -lt "$COUNT" ]; do
    # (an animation shown for more than two frames with nothing drawn in any: an effect may have a frame with nothing)
    said=$(awk '/^model: /{n++; if ($3 > 2 && $4 >= $3) empty++} END {print n + 0, empty + 0}' "$out/$c.log")
    saved=$(ls "$out/$c/exports" 2>/dev/null | wc -l | tr -d ' ')
    if [ "${said% *}" -ge 10 ] && [ "${said#* }" -le 1 ] && grep -q 'viewer: SAVED' "$out/$c.log" && [ "$saved" = 1 ]; then
        echo "character $c: ok (${said% *} animations)"
    else
        echo "character $c: FAIL (animations, empty: $said; saved: $saved)"; bad=1
    fi
    c=$((c + 1))
done
exit $bad
