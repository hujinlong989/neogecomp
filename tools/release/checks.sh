#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#
# A release's checks with the games themselves (docs/RELEASING.md), which CI cannot run, having no ROM set:
#   code     each game's translated 68000 and Z80 code against the interpreters, with made-up play (tools/check68k.sh,
#            tools/checkz80.sh). Only the games whose translated code, or the machine it runs on, is not as it was when
#            this passed last (the passes are kept in CHECKS_CACHE, ~/.cache/neogecomp/checks); ALL=1: every game
#   start    every program of the download started with its ROM set, on its translated code
#   online   two copies of a few games in a match over a slow line, the same to the end (tools/check_online.sh)
#   replay   a few games' matches kept and played back in step (tools/check_match_replay.sh)
# `code` builds what it runs and may add to work/<id>/entries.txt and translate again: never run it in a tree that a release
# is being built from. The others run the download's own programs, with no window and no GPU.
#   ROMS=folder tools/release/checks.sh DOWNLOAD    DOWNLOAD: Neogecomp-linux-x86_64.tar.gz, say, for the system it runs
#                                                   on, or the folder its programs are in
#   STEPS="code start online replay"   those steps only       JOBS=4   how many games at once
#   CODE="a b"  the games `code` looks at    SAMPLE="a b", REPLAY="a b"  the games of `online` and of `replay`
# Each step's output is in build/release-checks/. The last line is "checks: ok" or "checks: FAILED" with what did.
set -u
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
ROMS=${ROMS:-$ROOT/../neogeo-roms}
JOBS=${JOBS:-4}
STEPS=${STEPS:-code start online replay}
SAMPLE=${SAMPLE:-kof98 kof2002 garou lastbld2mm samsho2mm samsh5sp mslug mslug3 wjammers puzzledp}
REPLAY=${REPLAY:-kof98 kof2002 garou lastbld2mm samsho2mm samsh5sp rbff2 puzzledp}
CACHE=${CHECKS_CACHE:-$HOME/.cache/neogecomp/checks}
FRAMES=${FRAMES:-7000}
LOGS=$ROOT/build/release-checks
PROGRAMS=$LOGS/programs
mkdir -p "$LOGS" "$CACHE"
sha() { if command -v sha256sum >/dev/null; then sha256sum; else shasum -a 256; fi | cut -c1-64; }
# (what a game's `code` pass stands for: its translated code, and the machine and the checks it was run with)
key() { { echo "$FRAMES"; cat work/"$1"/gen/*.cpp work/"$1"/gen/*.h machine/*.cpp machine/*.h tools/check68k.sh tools/checkz80.sh; } 2>/dev/null | sha; }

# One game's step (the main part below runs this, JOBS at once)
if [ "${1:-}" = --one ]; then
    step=$2 g=$3
    log=$LOGS/$step-$g.log
    export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ROMS
    case $step in
    code)
        if [ "${ALL:-}" != 1 ] && [ -f "$CACHE/$(key "$g")" ]; then echo "code $g: passed before"; exit 0; fi
        { GAME=$g tools/check68k.sh "$ROMS" "$FRAMES" --auto 1 && GAME=$g tools/checkz80.sh "$ROMS" "$FRAMES" --auto 1; } > "$log" 2>&1
        ok=$?
        [ $ok != 0 ] || touch "$CACHE/$(key "$g")"
        rm -rf "build/$g" "build/$g-check"
        more=$(sed -n 's/^check68k: \([0-9]* new places\).*/ (\1)/p' "$log" | tr -d '\n') ;;
    start)
        set_=$(sed -n 's/^rom_set = //p' "games/$g/game.cfg" | head -1)
        given=$ROMS; [ ! -e "$ROMS/$set_.zip" ] || given=$ROMS/$set_.zip
        home=$(mktemp -d)
        "$PROGRAMS/$g/$g" --roms "$given" --settings "$home/settings.ini" --saves "$home/saves" --software --mute --frames 600 > "$log" 2>&1
        ok=$?
        rm -rf "$home"; more=""
        ! grep -q "^interpreted build" "$log" || { ok=1; more=" (no translated code)"; } ;;
    online)
        BUILDS=$PROGRAMS NO_LOCK=1 EXTRA=--software FAKE=40:10:2 PORT=$((7911 + $(printf %s "$g" | cksum | cut -d' ' -f1) % 2000 * 4)) \
            tools/check_online.sh "$ROMS" "$g" > "$log" 2>&1
        ok=$?; more="" ;;
    replay)
        BUILDS=$PROGRAMS tools/check_match_replay.sh "$ROMS" "$g" > "$log" 2>&1
        ok=$?; more="" ;;
    esac
    if [ $ok = 0 ]; then echo "$step $g: ok$more"; else echo "$step $g: FAILED$more: $(tail -1 "$log" | cut -c1-200) ($log)"; fi
    exit 0
fi

ALLGAMES=$(for cfg in games/*/game.cfg; do basename "$(dirname "$cfg")"; done)
from=${1:-}
case " $STEPS " in
*" start "* | *" online "* | *" replay "*)
    [ -e "$from" ] || { echo "usage: tools/release/checks.sh DOWNLOAD (or STEPS=code tools/release/checks.sh)" >&2; exit 1; }
    rm -rf "$PROGRAMS" "$LOGS/download"
    mkdir -p "$PROGRAMS" "$LOGS/download"
    case $from in
    *.tar.gz) tar -xzf "$from" -C "$LOGS/download" ;;
    *.zip) if command -v ditto >/dev/null; then ditto -x -k "$from" "$LOGS/download"; else unzip -q "$from" -d "$LOGS/download"; fi ;;
    esac
    [ -d "$from" ] || from=$LOGS/download
    launcher=$(find "$from" -name neogecomp-launcher -type f | head -1)
    [ -n "$launcher" ] || { echo "no neogecomp-launcher in $from" >&2; exit 1; }
    folder=$(cd "$(dirname "$launcher")" && pwd)
    for g in $ALLGAMES; do
        mkdir -p "$PROGRAMS/$g"
        ln -s "$folder/$g" "$PROGRAMS/$g/$g"
    done ;;
esac
: > "$LOGS/results.txt"
export ROMS CACHE FRAMES CHECKS_CACHE="$CACHE" ALL="${ALL:-}"
for step in $STEPS; do
    case $step in
    code) games=${CODE:-$ALLGAMES} ;;
    start) games=$ALLGAMES ;;
    online) games=$SAMPLE ;;
    replay) games=$REPLAY ;;
    *) echo "no step $step" >&2; exit 1 ;;
    esac
    echo "[$(date '+%H:%M:%S')] $step: $(echo $games | wc -w | tr -d ' ') games"
    printf '%s\n' $games | xargs -P "$JOBS" -n 1 "$ROOT/tools/release/checks.sh" --one "$step" >> "$LOGS/results.txt"
    # (each game must have said something: a check that never ran has not passed)
    for g in $games; do
        grep -q "^$step $g: " "$LOGS/results.txt" || echo "$step $g: FAILED: nothing said" >> "$LOGS/results.txt"
    done
    echo "[$(date '+%H:%M:%S')] $step: $(grep -c "^$step .*: ok\|^$step .*: passed before" "$LOGS/results.txt") passed, $(grep -c "^$step .*: FAILED" "$LOGS/results.txt") failed"
done
if grep "FAILED" "$LOGS/results.txt"; then echo "checks: FAILED"; exit 1; fi
echo "checks: ok"
