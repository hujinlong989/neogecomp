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
    for wide in pictures[1:]:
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
