#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
"""The training mode's readouts and refills (runtime/fight.cpp) in The King of Fighters 2002, as the player reads them:
    jump      a jump's frames: leaving the ground, in the air, landing
    throw     a command throw has its numbers, and the moves after it have theirs (a throw once stopped them for good)
    refill    life at half in the middle of a combo is made full, the combo counting on, and nobody is knocked out
No window, no GPU, no translated code needed. About 30 seconds.
    tools/check_frames.py PROGRAM [--roms DIR]    PROGRAM: kof2002's neogecomp-headless (tools/build_headless.sh)"""
import argparse
import concurrent.futures
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

UP, DOWN, LEFT, RIGHT, A, B, C, D = (1 << n for n in range(8))
KYO, DAIMON = 0, 2
LIFE2 = 0x108438  # (player 2's life: games/kof2002/src/game.cpp)


class Game:
    def __init__(self, program, roms, folder, character):
        self.base = [str(program), '--roms', str(roms), '--features']
        self.state = Path(folder) / f'{character}.state'
        said = self.run('--training', '--match', f'{character}:0:{self.state}', '--frames', 14000)
        found = re.search(r'^match: (\d+) of', said, re.M)
        if not found:
            raise SystemExit('kof2002: no match reached')
        self.first = int(found.group(1)) + 1

    def run(self, *arguments):
        done = subprocess.run(self.base + [str(a) for a in arguments], capture_output=True, text=True,
                              env=dict(os.environ, NEOGECOMP_OVERLAY='1', NEOGECOMP_DUMMY_LOG='1'))
        if done.returncode:
            raise SystemExit('kof2002: the program stopped: ' + done.stderr[-300:])
        return done.stdout + done.stderr

    def play(self, frames, presses, *more):
        """The lines shown, each with the first frame (from the state's) it was, and player 2's life frame by frame"""
        said = self.run('--load-state', self.state, '--frames', frames, *more,
                        *[a for at, count, held in presses for a in ('--press', f'{self.first + at}:{count}:{held:x}:0:0')])
        lines = {}
        for frame, words in re.findall(r'^frame (\d+): (.*)$', said, re.M):
            lines.setdefault(words, int(frame) - self.first)
        return lines, [int(v) for v in re.findall(r' life -?\d+ (-?\d+) ', said)]


# (up to the dummy in its corner, then Daimon's throw: a half circle back, forward and A)
THROW = [(230, 300, RIGHT), (600, 30, RIGHT)] + \
    [(630 + 3 * n, 3, held) for n, held in enumerate((RIGHT, RIGHT | DOWN, DOWN, DOWN | LEFT, LEFT))] + [(645, 3, RIGHT), (648, 4, RIGHT | A)]


def jump(program, roms, folder):
    lines, _ = Game(program, roms, folder, KYO).play(400, [(300, 20, UP)])
    return 'jump  startup 4  air 33  landing 4' in lines, sorted(lines)


def throw(program, roms, folder):
    lines, _ = Game(program, roms, folder, DAIMON).play(1150, THROW + [(1050, 3, B)])
    thrown = [at for words, at in lines.items() if re.fullmatch(r'startup 1  active 1  recovery \d{3}', words)]
    after = [at for words, at in lines.items() if words.startswith('startup') and thrown and at > thrown[0]]
    return bool(thrown and after), lines


def refill(program, roms, folder):
    game = Game(program, roms, folder, KYO)
    # (a hit, and before the next one lands life put at 10 of 102)
    blows = [(230, 300, RIGHT), (540, 3, C), (580, 3, C), (620, 3, C)]
    _, life = game.play(700, blows)
    hit = next((n for n in range(1, len(life)) if life[n] < life[n - 1]), None)
    if hit is None:
        return False, 'nothing hit'
    _, life = game.play(700, blows, '--poke', f'{game.first + hit + 2}:1:{LIFE2:x}:000a')
    # (full within two frames, though the fighter still reels)
    return max(life[hit + 1:hit + 6]) == 102 and min(life) > 0, life[hit - 1:hit + 8]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('program', type=Path)
    parser.add_argument('--roms', type=Path, default=Path('../neogeo-roms'))
    given = parser.parse_args()
    roms = given.roms / 'kof2002' if (given.roms / 'kof2002').is_dir() else given.roms
    bad = 0
    with tempfile.TemporaryDirectory() as folder, concurrent.futures.ThreadPoolExecutor(2) as pool:
        parts = {}
        for part in (jump, throw, refill):
            own = Path(folder) / part.__name__
            own.mkdir()
            parts[part.__name__] = pool.submit(part, given.program, roms, own)
        for name, result in parts.items():
            right, found = result.result()
            print(f'kof2002: {name}: ' + ('ok' if right else f'FAIL: {found}'))
            bad += not right
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
