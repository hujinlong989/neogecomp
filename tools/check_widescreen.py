#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
"""Drive both players to opposite walls. Requires each game's neogecomp-headless."""
import argparse
from pathlib import Path
import struct
import subprocess
import tempfile
import zlib


def picture(path, width):
    # port/png_write.h writes a single unfiltered RGB stream.
    png = path.read_bytes()
    assert struct.unpack_from(">II", png, 16) == (width, 224), path
    start = png.index(b"IDAT")
    length = struct.unpack_from(">I", png, start - 4)[0]
    data = zlib.decompress(png[start + 4:start + 4 + length])
    stride = 1 + width * 3
    assert len(data) == 224 * stride
    return [data[y + 1:y + stride] for y in range(0, len(data), stride)]


def check(game, frame, choose, folder, args):
    runner = [args.builds / (args.prefix + game) / "neogecomp-headless", "--rom", args.roms]
    state = folder / "fight.state"
    presses = [item for f in choose for item in ("--press", f"{f}:4:10")]
    subprocess.run(runner + ["--training", "--frames", str(frame), *presses,
                              "--save-state", f"{frame}:{state}"], check=True)
    hashes, pictures = [], []
    for mode in range(3):
        log, shot = folder / "state.log", folder / "fight.png"
        subprocess.run(runner + ["--load-state", state, "--feature", f"widescreen={mode}",
                                  "--frames", "470", "--press", f"{frame+10}:450:4:8",
                                  "--state-log", log, "--shot", f"{frame+450}:{shot}"], check=True)
        hashes.append(log.read_bytes().splitlines())
        pictures.append(picture(shot, 406 if mode else 320))
    assert len(hashes[0]) == 470 and hashes[0] == hashes[1], "Invisible walls changed board state"
    assert hashes[0] != hashes[2], "Playable did not change the fight"
    for original, wide in zip(*pictures[:2]):
        assert original[8*3:312*3] == wide[51*3:355*3], "Visible centre changed"
    def pan(direction, ticks, mode):
        subprocess.run(runner + ["--load-state", state, "--feature", f"widescreen={mode}",
                                  "--frames", str(ticks), "--press", f"{frame+10}:460:{direction}:{direction}",
                                  "--shot", f"{frame+ticks}:{shot}"], check=True)
        return picture(shot, 406 if mode else 320)

    def matches(a, b, xs, ys, shift):
        same = sum(a[y][x*3:x*3+3] == b[y][(x+shift)*3:(x+shift)*3+3] for y in ys for x in xs)
        return same / (len(xs) * len(ys))

    if game == "lastbld2":
        # The wheel on the left and debris on the right belong to separate
        # sprite planes. Compare them with the same scenery scrolled on-screen.
        start = pan(4, 5, 2)
        assert matches(start, pan(4, 90, 0), range(4, 42), range(131, 213), 82) > .87
        assert matches(start, pan(8, 180, 0), range(365, 399), range(160, 192), -283) > .70
    if game == "wakuwak7":
        # The storefront and the beach must be on opposite ends, even
        # though the hardware's sprite coordinates wrap after 512 pixels.
        for direction, x, shift in [(4, 0, 8), (8, 366, -94)]:
            corner = pan(direction, 460, 2)
            original = pan(direction, 460, 0)
            assert matches(corner, original, range(x, x+40), range(36, 92), shift) > .80
        # At maximum zoom-out the board shows all 40 tiles. Nothing from
        # the far side should reappear beyond either end of that map.
        for y in range(224):
            assert pictures[1][y][:43*3] == pictures[1][y][-43*3:] == bytes(43*3)
    for wide in pictures[2 if game == "wakuwak7" else 1:]:
        for edge in (0, 363):
            pixels = {row[x:x+3] for row in wide for x in range(edge*3, (edge+43)*3, 3)}
            assert len(pixels) > 16, "Empty side of the stage"
    print(game, "passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("roms", type=Path)
    parser.add_argument("--builds", type=Path, default=Path("build"))
    parser.add_argument("--prefix", default="")
    options = parser.parse_args()
    with tempfile.TemporaryDirectory() as temp:
        for case in [("garou", 5600, range(1600, 3901, 40)),
                     ("lastbld2", 4900, range(2800, 3401, 60)),
                     ("wakuwak7", 5600, range(1500, 3401, 40))]:
            check(*case, Path(temp), options)
