#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
# The hit boxes on their fighters at every zoom, for the games whose picture zooms out as the fighters part
# (tools/check_zoom_boxes.py): each game's training session run headless to its first round (Start in Training, the
# first characters chosen), then player 1 steps away from player 2 a few steps at a time, standing between them, to the
# stage's edge (the picture zooming out step by step), player 2 jumps (the camera rising), and player 1 steps back in;
# each frame's boxes, picture and memory logged and measured.
#   tools/check_zoom.sh ROMS [GAME...]   (BUILDS=build: each game's build, BUILDS/<id>/neogecomp-headless; KEEP=1: the
#                                        log kept, work/<id>/zoom/box.log)
set -e
cd "$(dirname "$0")/.."
ROMS=${1:?usage: tools/check_zoom.sh ROMS [GAME...]}
shift
GAMES=${*:-lastbld2 wakuwak7 samsho2 samsh5sp aof3 kizuna lastblad samsho5 samsho4 samsho3 samsho}
BUILDS=${BUILDS:-./build}
fail=0
for g in $GAMES; do
    run=$BUILDS/$g/neogecomp-headless
    [ -x $run ] || { echo "$g: not built"; fail=1; continue; }
    RIGHT=""
    case $g in
    # (FIGHT: a frame of the first round, both standing; CHOOSE: the frames player 1's A chooses at the select screens;
    # STEPS of HOLD frames: player 1's way to the stage's edge)
    lastbld2) FIGHT=4900 CHOOSE=$(seq 2800 60 3400) STEPS=14 HOLD=8 ;;
    wakuwak7) FIGHT=5600 CHOOSE=$(seq 1500 40 3400) STEPS=24 HOLD=12 ;;
    samsho2) FIGHT=5000 CHOOSE=$(seq 3400 20 4200) STEPS=14 HOLD=8 ;;
    samsh5sp | samsho5) FIGHT=4250 CHOOSE=$(seq 3080 40 3240) STEPS=14 HOLD=8 ;;
    # (each side's character, technique and level)
    samsho4) FIGHT=3560 CHOOSE="1960 2060 2330 2400 2590 2690" STEPS=14 HOLD=8 ;;
    samsho3) FIGHT=4840 CHOOSE="$(seq -s " " 1000 100 3000)" STEPS=14 HOLD=8 ;;
    samsho) FIGHT=4280 CHOOSE="$(seq -s " " 1000 100 3000)" STEPS=14 HOLD=8 ;;
    aof3) FIGHT=3000 CHOOSE=$(seq 2480 40 2680) STEPS=24 HOLD=12 ;;
    lastblad) FIGHT=4000 CHOOSE=$(seq 2900 60 3260) STEPS=14 HOLD=8 ;;
    # (two different fighters a side: a step to the right, RIGHT, between the two choices)
    kizuna) FIGHT=5750 CHOOSE="4440 4560 4680 4800 $(seq 4980 40 5180)" RIGHT="4500 4620 4740" STEPS=24 HOLD=12 ;;
    *) echo "$g: no zoom to check"; continue ;;
    esac
    out=work/$g/zoom
    mkdir -p $out
    P=""
    for f in $CHOOSE; do P="$P --press $f:4:10"; done
    for f in $RIGHT; do P="$P --press $f:4:8"; done
    $run --rom "$ROMS" --training --frames $FIGHT $P --save-state $FIGHT:$out/fight.state > $out/to-fight.log 2>&1
    # (from the round's frame: 60 standing, then steps away (left: 8 frames held, 24 let go), a jump of player 2's at
    # the edge, steps back in (right), player 2 stepping away (right) and back)
    P="" f=$((FIGHT + 60))
    for i in $(seq 1 $STEPS); do P="$P --press $f:$HOLD:4:0"; f=$((f + HOLD + 24)); done
    P="$P --press $f:10:0:1"; f=$((f + 70))
    for i in $(seq 1 $((STEPS - 2))); do P="$P --press $f:$HOLD:8:0"; f=$((f + HOLD + 24)); done
    for i in $(seq 1 6); do P="$P --press $f:$HOLD:0:8"; f=$((f + HOLD + 24)); done
    end=$((f + 40))
    $run --rom "$ROMS" --features --load-state $out/fight.state --frames $((end - FIGHT)) $P --box-log $out/box.log $FIGHT-$end \
        > $out/run.log 2>&1
    echo "$g:"
    python3 tools/check_zoom_boxes.py $g $out/box.log || fail=1
    [ -n "$KEEP" ] || rm -f $out/box.log # (some hundreds of MB)
done
exit $fail
