#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of neogecomp; from cps2recomp: https://github.com/tmcleroy/cps2recomp
# The match replays' check (port/match_replay.h): a scripted two-player match is kept as a file by itself, and the
# file played with --match-replay runs to its end with every hash the recording took agreeing ("in step"). One game
# at a time, one window (hidden) at a time.
#   tools/check_match_replay.sh ROMS [GAME...]   (BUILDS=build: the folder of each game's build, BUILDS/<id>/<id>;
#   FRAMES=9000 PLAY_FRAMES=8000: how long the match is recorded and the file played (a game whose rounds last longer
#   needs more of both); CUT=1: also one match after another, each its own file (CUT_ONLY=1: that alone); ONLINE=1: also online)
set -e
cd "$(dirname "$0")/.."
ROMS=${1:?usage: tools/check_match_replay.sh ROMS [GAME...]}
shift
GAMES=${*:-$(for cfg in games/*/game.cfg; do basename "$(dirname "$cfg")"; done)}
BUILDS=${BUILDS:-./build}
FRAMES=${FRAMES:-9000}
# (both players: coins and Start, a pick of the first character, then the sticks and buttons moving for the rest)
MOVES=$(awk -v n=$FRAMES 'BEGIN { f = 5200; for (i = 0; f < n; i++) { k = 2 + (i * 7) % 9; printf " --press %d:%d:%d:1 --press %d:%d:%d:2", f, k, 2 ^ (i % 8), f + 3, k, 2 ^ ((i * 3) % 8); f += k + 1 + i % 3 } }')
START="--system 4100:5:0x10 --system 4120:5:0x20 --press 4300:5:0x10 --press 4400:5:0x10 --press 4500:5:0x10 --press 4600:5:0x10 --press 4700:5:0x10 --press 4800:5:0x10 --press 4900:5:0x10:2 --press 5000:5:0x10:2 --press 5100:5:0x10:2"
# (The puzzle games whose one player's game is levels, not a match: 1P starts, then 2P comes in)
puzzle() { case $1 in puzzledp|puzzldpr|popbounc|flipshot|miexchng|bangbead|pbobbl2n) true ;; *) false ;; esac; }
PUZZLE_START="--system 4100:5:0x10 --press 4200:5:0x10 --press 4280:5:0x10 --system 4420:5:0x20 --press 4500:5:0x10 --press 4600:5:0x10:2 --system 4700:5:0x20 --press 4800:5:0x10 --press 4860:5:0x10:2 --press 4920:5:0x10 --press 4980:5:0x10:2 --press 5040:5:0x10 --press 5100:5:0x10:2"
# (Games whose first choice is one player's game: the one against an opponent, or a second player, is below it, or two to the right)
versus() { case $1 in
    magdrop2) echo "--system 4100:5:0x10 --press 4180:5:0x10 --press 4230:4:0x02 --press 4260:5:0x10" ;;
    gururin) echo "--system 4100:5:0x10 --press 4220:4:0x02 --press 4260:5:0x10" ;;
    zintrckb) echo "--system 4100:5:0x10 --press 4200:4:0x08 --press 4260:5:0x10" ;;
    pnyaa) echo "--system 4100:5:0x10 --press 4210:4:0x08 --press 4260:5:0x10 --press 4600:5:0x10:2" ;;
    totc) echo "--system 4100:5:0x10 --press 4350:4:0x08 --press 4400:4:0x08 --press 4450:5:0x10 --press 4600:5:0x10 --press 4660:5:0x10:2" ;;
    esac; }
# (sports games: NEOGECOMP_TEST_KO does nothing there, so nobody is sure to win)
sports() { case $1 in sdodgeb|goalx3|twsoc96|bstars2|ssideki*|neocup98|pgoal|fbfrenzy|socbrawl|pspikes2) return 0 ;; *) return 1 ;; esac; }
# (More puzzle games NEOGECOMP_TEST_KO does nothing in: CUT's matches are between two players there too)
pair() { case $1 in magdrop2|gururin|panicbom|ghostlop|zintrckb|totc|pnyaa) true ;; *) puzzle $1 ;; esac; }
fail=0
for g in $GAMES; do
    [ -z "$ONLINE_ONLY$CUT_ONLY" ] || break
    [ -x $BUILDS/$g/$g ] || { echo "$g: not built"; continue; }
    out=work/$g/match
    # (Super Dodge Ball only takes Start on its title screens, and a match lasts several thousand frames: Start pressed all the way
    # from the first title on, both players, then their characters picked; World Heroes 2 Jet's opening takes no Start either)
    start=$START
    { [ $g != sdodgeb ] && [ $g != wh2j ] && [ $g != wh2 ] && [ $g != wh1 ]; } || start=$(awk 'BEGIN { for (f = 1900; f < 4300; f += 97) printf " --system %d:5:0x10 --system %d:5:0x20", f, f + 40
        for (f = 4300; f < 5200; f += 60) printf " --press %d:5:0x10 --press %d:5:0x10:2", f, f + 20 }')
    ! puzzle $g || start=$PUZZLE_START
    # (Bang Bead's and Puzzle Bobble 2's second player only comes in with a Start during play: Start over and over, both
    # players' controls moving between, as CUT's; Bang Bead's rounds are long, FRAMES=16000 PLAY_FRAMES=12000)
    { [ $g != bangbead ] && [ $g != pbobbl2n ]; } || start=$(awk 'BEGIN { srand(7)
        for (p = 1; p <= 2; p++) { f = 4200 + 100 * p; while (f < 5200) { k = 2 + int(rand() * 8); printf " --press %d:%d:%d:%d", f, k, 2 ^ int(rand() * 8), p; f += k + 1 + int(rand() * 3) } }
        for (f = 4100; f < 9000; f += 300) printf " --system %d:5:0x10 --system %d:5:0x20", f, f + 20 }')
    [ -z "$(versus $g)" ] || start="$(versus $g) --press 4500:5:0x10 --press 4700:5:0x10 --press 4900:5:0x10"
    rm -rf $out
    mkdir -p $out
    NEOGECOMP_HIDDEN_WINDOW=1 NEOGECOMP_REPORT_STATE=1 $BUILDS/$g/$g --roms "$ROMS" --saves $out --mute --frames $FRAMES $start $MOVES > $out/record.log 2>&1 || true
    file=$(ls $out/replays/*.ngr 2>/dev/null | head -1)
    if [ -z "$file" ]; then
        echo "$g: FAIL: no match kept ($(grep '^replay:' $out/record.log | tr '\n' ' ')) ($out/record.log)"; fail=1; continue
    fi
    NEOGECOMP_HIDDEN_WINDOW=1 NEOGECOMP_REPORT_STATE=1 $BUILDS/$g/$g --roms "$ROMS" --saves $out --mute --frames ${PLAY_FRAMES:-8000} --match-replay "$file" > $out/play.log 2>&1 || true
    if grep -q '^replay: over after [0-9]* frames, in step' $out/play.log && ! grep -q 'out of step' $out/play.log; then
        echo "$g: ok: $(grep '^replay: kept' $out/record.log | head -1 | sed 's/^replay: //'); $(grep '^replay: over' $out/play.log)"
    else
        echo "$g: FAIL: $(grep '^replay:' $out/play.log | tr '\n' ' ') ($out/play.log)"; fail=1
    fi
done

# CUT=1: each match is a file of its own. Made-up play through one match into the next, 1P against the computer
# (the puzzle games: two players, the loser's rematch): NEOGECOMP_TEST_KO has player 1 lose a round and win two (runtime/fight.cpp),
# so the matches follow one another as fast as the game goes from one to the next (1P on to the next opponent, a
# continue). Kept: several files, none with more rounds than a match has (3; KOF's team battles and Waku Waku 7's
# matches, which stay a round from one to the next, are one, and so are Kizuna Encounter's, a single round each), each as
# the game played it (the second, a match begun
# where the one before it ended, played in step)
if [ -n "$CUT" ]; then
    CUT_FRAMES=${CUT_FRAMES:-30000}
    for g in $GAMES; do
        PLAYERS=1
        ! pair $g || PLAYERS=2
        [ -x $BUILDS/$g/$g ] || { echo "$g cut: not built"; continue; }
        # (the rounds a file lists are the times Game::playing began: Matrimelee's goes off and on in some moves)
        case $g in kof*|kog|kf2k*|wakuwak7|kizuna|goalx3|twsoc96) most=1 ;; matrim) most=6 ;; *) most=3 ;; esac
        # (the side that loses each round in turn, counted from the attract mode's fights too: in the team battles of KOF
        # '99, 2000 and 2001 (teams of three and a striker; 2001's may be one fighter and three strikers) and 2002 player 1
        # loses fewer, or wins too few to cut)
        # (3 Count Bout is won by a pin or on time, which made-up play only does with the other side always the weaker one;
        # its matches last up to three minutes: FRAMES=19000 PLAY_FRAMES=16000 CUT_FRAMES=45000 CUT_PLAY_FRAMES=20000)
        case $g in kof99|kof2000|kof2kpls|kof2001|kf2k1pls|kof2002|kf2k2mp2) ko=1,2,2,2,2 ;; 3countb) ko=2 ;; *) ko=1,2,2 ;; esac
        # (how many player 1 wins at least: made-up play seldom pins anybody in 3 Count Bout)
        case $g in 3countb) least=1 ;; *) least=2 ;; esac
        out=work/$g/match-cut
        rm -rf $out
        mkdir -p $out
        first=4100
        [ $g != sdodgeb ] || first=1900 # (its first title screen: see above)
        # (Zintrick, a prototype, stops for good when the other player's Start comes while a match says READY)
        lone=0; [ $g != zintrckb ] || lone=1
        # (Start opens a menu in Treasure of the Caribbean that made-up play then leaves the match by)
        every=300; [ $g != totc ] || every=4000
        play=$(awk -v n=$CUT_FRAMES -v pl=$PLAYERS -v first=$first -v lone=$lone -v every=$every 'BEGIN { srand(7)
            for (p = 1; p <= pl; p++) { f = 4200 + 100 * p; while (f < n) { k = 2 + int(rand() * 8); printf " --press %d:%d:%d:%d", f, k, 2 ^ int(rand() * 8), p; f += k + 1 + int(rand() * 3) } }
            for (f = first; f < n; f += every) { printf " --system %d:5:0x10", f; if (pl == 2 && !lone) printf " --system %d:5:0x20", f + 20 } }')
        play="$(versus $g) $play"
        NEOGECOMP_TEST_KO=$ko NEOGECOMP_HIDDEN_WINDOW=1 $BUILDS/$g/$g --roms "$ROMS" --saves $out --mute --frames $CUT_FRAMES $play > $out/record.log 2>&1 || true
        kept=$(grep -c '^replay: kept' $out/record.log || true)
        rounds=$(grep '^replay: kept' $out/record.log | sed 's/.*, \([0-9]*\) rounds,.*/\1/' | tr '\n' ' ')
        over=$(for r in $rounds; do [ $r -le $most ] || echo $r; done)
        # (a sports game: NEOGECOMP_TEST_KO does nothing there, whoever wins is made-up play's doing)
        # (1P: matches player 1 won, each followed by the next opponent's: the cut that waits on no continue)
        won=$(grep '^replay: kept' $out/record.log | grep -c 'P1 won' || true)
        if [ $kept -lt 3 ] || [ -n "$over" ] || { [ $PLAYERS = 1 ] && [ $won -lt $least ] && ! sports $g; }; then
            echo "$g cut: FAIL: $kept kept, $won won by player 1, rounds: $rounds(at most $most each) ($out/record.log)"; fail=1; continue
        fi
        file=$(ls $out/replays/*.ngr | sed -n 2p)
        NEOGECOMP_TEST_KO=$ko NEOGECOMP_HIDDEN_WINDOW=1 $BUILDS/$g/$g --roms "$ROMS" --saves $out --mute --frames ${CUT_PLAY_FRAMES:-12000} --match-replay "$file" > $out/play.log 2>&1 || true
        if grep -q '^replay: over after [0-9]* frames, in step' $out/play.log && ! grep -q 'out of step' $out/play.log; then
            echo "$g cut: ok: $kept matches kept ($won won by player 1), rounds: $rounds; the second $(grep '^replay: over' $out/play.log | sed 's/^replay: //')"
        else
            echo "$g cut: FAIL: the second: $(grep '^replay:' $out/play.log | tr '\n' ' ') ($out/play.log)"; fail=1
        fi
    done
fi

# ONLINE=1: the same, as a match online: two copies on this machine (hosting and joining; both windows hidden), each with
# its own saves folder, both keep the match (the session from its character select), and each file plays again in step.
if [ -n "$ONLINE" ]; then
    PORT=${PORT:-7931}
    for g in $GAMES; do
        [ -x $BUILDS/$g/$g ] || continue
        out=work/$g/match-online
        rm -rf $out
        mkdir -p $out/host $out/join
        side() { # seed
            awk -v seed="$1" -v n=$FRAMES 'BEGIN { srand(seed); for (f = 300; f < 4500; f += 150) printf "--system %d:5:0x10 --press %d:5:0x10 ", f, f + 60
                for (f = 4500; f < n; f += k) { k = 3 + int(rand() * 20); printf "--press %d:%d:%d ", f, k, 1 + int(rand() * 255) } }'
        }
        NEOGECOMP_HIDDEN_WINDOW=1 $BUILDS/$g/$g --roms "$ROMS" --saves $out/host --mute --frames $FRAMES --host $PORT --net-service off --net-name HOST $(side 1) > $out/host.log 2>&1 &
        sleep 1
        NEOGECOMP_HIDDEN_WINDOW=1 $BUILDS/$g/$g --roms "$ROMS" --saves $out/join --mute --frames $FRAMES --join 127.0.0.1:$PORT --net-service off --net-name GUEST $(side 2) > $out/join.log 2>&1 || true
        wait
        for who in host join; do
            file=$(ls $out/$who/replays/*.ngr 2>/dev/null | head -1)
            if [ -z "$file" ]; then
                echo "$g online: $who: FAIL: no match kept ($(grep '^replay:' $out/$who.log | tr '\n' ' '))"; fail=1; continue
            fi
            NEOGECOMP_HIDDEN_WINDOW=1 $BUILDS/$g/$g --roms "$ROMS" --saves $out/$who --mute --frames $FRAMES --match-replay "$file" > $out/$who-play.log 2>&1 || true
            if grep -q '^replay: over after [0-9]* frames, in step' $out/$who-play.log && ! grep -q 'out of step' $out/$who-play.log; then
                echo "$g online: $who: ok: $(grep '^replay: kept' $out/$who.log | head -1 | sed 's/^replay: //'); $(grep '^replay: over' $out/$who-play.log)"
            else
                echo "$g online: $who: FAIL: $(grep '^replay:' $out/$who-play.log | tr '\n' ' ')"; fail=1
            fi
        done
    done
fi
exit $fail
