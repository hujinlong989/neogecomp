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


def made_from(game):
    # (a hack is checked as the game it is made from)
    for line in Path(f"games/{game}/game.cfg").read_text().splitlines():
        if line.startswith("mod_of = "):
            return line.split(" = ")[1].strip()
    return game


def check(game, frame, choose, folder, args):
    runner = [args.builds / (args.prefix + game) / "neogecomp-headless", "--rom", args.roms]
    program, game = game, made_from(game)
    state = args.state or folder / "fight.state"
    presses = [item for f in choose for item in ("--press", f"{f}:4:10")]
    if game == "kizuna":
        presses += [item for f in (4500, 4620, 4740) for item in ("--press", f"{f}:4:8")]
    if not args.state:
        subprocess.run(runner + ["--training", "--frames", str(frame), *presses,
                                  "--save-state", f"{frame}:{state}"], check=True)
    hashes, pictures = [], []
    for mode in range(3):
        log, shot = folder / "state.log", folder / "fight.png"
        subprocess.run(runner + ["--load-state", state, "--feature", f"widescreen={int(mode > 0)}",
                                  "--feature", f"widescreen_walls={int(mode == 1)}",
                                  "--frames", "470", "--press", f"{frame+10}:450:4:8",
                                  "--state-log", log, "--shot", f"{frame+450}:{shot}"], check=True)
        hashes.append(log.read_bytes().splitlines())
        pictures.append(picture(shot, 406 if mode else 320))
    assert len(hashes[0]) == 470 and hashes[0] == hashes[1], "Invisible walls changed board state"
    assert hashes[0] != hashes[2], "Widescreen did not change the fight"
    for original, wide in zip(*pictures[:2]):
        assert original[8*3:312*3] == wide[51*3:355*3], "Visible centre changed"
    def pan(direction, ticks, mode):
        subprocess.run(runner + ["--load-state", state, "--feature", f"widescreen={int(mode > 0)}",
                                  "--feature", f"widescreen_walls={int(mode == 1)}",
                                  "--frames", str(ticks), "--press", f"{frame+10}:460:{direction}:{direction}",
                                  "--shot", f"{frame+ticks}:{shot}"], check=True)
        return picture(shot, 406 if mode else 320)

    def matches(a, b, xs, ys, shift):
        same = sum(a[y][x*3:x*3+3] == b[y][(x+shift)*3:(x+shift)*3+3] for y in ys for x in xs)
        return same / (len(xs) * len(ys))

    if game.startswith("kof") or game in ("svc", "breakers", "breakrev", "samsho2", "matrim", "rotd", "samsh5sp", "aof3", "kizuna",
                                           "samsho", "samsho3", "samsho4", "samsho5",
                                           "fatfury1", "fatfury2", "fatfursp", "fatfury3",
                                           "rbff1", "rbffspec", "rbff2",
                                           "wh1", "wh2", "wh2j", "whp",
                                           "aof", "aof2", "savagere", "doubledr", "aodk", "ninjamas", "kabukikl", "karnovr", "galaxyfg"):
        for direction in (4, 8):
            arena = pan(direction, 450, 2)
            walls = pan(direction, 450, 1)
            for x in (0, 363):
                assert len({row[x*3:(x+43)*3] for row in arena}) > 32, "Missing stage plane"
            # Portraits are sprites while names are FIX. They must stay
            # together even when the camera reaches the old limits.
            if game in ("kof96", "kof97", "kof98", "kof2002"):
                for x in (62, 330):
                    assert matches(arena, walls, range(x, x+12), range(15, 29), 0) > .95, "Portrait moved"
    if game == "samsho2":
        # Only P1 retreats. Zoom now pivots near the left end and the
        # floor runs out before the full 43-pixel margin. The white
        # trousers should remain on screen, clear of the left edge.
        subprocess.run(runner + ["--load-state", state, "--feature", "widescreen=1",
                                  "--feature", "widescreen_walls=0", "--frames", "450",
                                  "--press", f"{frame+10}:440:4:0", "--shot", f"{frame+450}:{shot}"], check=True)
        solo = picture(shot, 406)
        def white(start):
            return sum(min(row[x*3:x*3+3]) > 190 for row in solo[162:205] for x in range(start, start+10))
        assert white(0) < 10 and white(40) > 50, "Zoom clipped the retreating fighter"
    if game == "lastbld2":
        # The wheel on the left and debris on the right belong to separate
        # sprite planes. Compare them with the same scenery scrolled on-screen.
        start = pan(4, 5, 2)
        assert matches(start, pan(4, 90, 0), range(4, 42), range(131, 213), 82) > .87
        assert matches(start, pan(8, 180, 0), range(365, 399), range(160, 192), -283) > .70
    if game == "lastblad":
        # The autumn stage reserves two fewer sprites before its floor than
        # the bamboo grove. A fixed first sprite leaves a gap at both ends.
        alternate = [item for f in choose for item in ("--press", f"{f}:4:10", "--press", f"{f-12}:6:8")]
        subprocess.run(runner + ["--training", "--frames", str(frame), *alternate,
                                  "--save-state", f"{frame}:{state}"], check=True)
        for direction, x in [(4, 0), (8, 405)]:
            corner = pan(direction, 450, 2)
            assert len({row[3*x:3*x+3] for row in corner}) > 8, "Missing autumn scenery"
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
    # (Double Dragon too shows its whole stage zoomed out, in the 320 pixels)
    for wide in pictures[2 if game in ("wakuwak7", "doubledr") else 1:]:
        for edge in (0, 363):
            pixels = {row[x:x+3] for row in wide for x in range(edge*3, (edge+43)*3, 3)}
            assert len(pixels) > 16, "Empty side of the stage"
    if game == "garou":
        # Rock's street. Walk both fighters into each corner. The board masks
        # individual sprite columns beyond its original left and right edges.
        alternate = [item for f in choose for item in ("--press", f"{f}:4:10", "--press", f"{f-12}:6:8")]
        subprocess.run(runner + ["--training", "--frames", str(frame), *alternate,
                                  "--save-state", f"{frame}:{state}"], check=True)
        for direction, xs in [(4, range(24)), (8, range(382, 406))]:
            corner = pan(direction, 460, 2)
            assert any(corner[y][:3] != bytes(3) for y in range(80)), "Missing left scenery"
            # The fighters' red clothing reaches past the old clipping line.
            assert sum(corner[y][3*x] > 150 and corner[y][3*x+1] < 70
                       for y in range(112, 202) for x in xs) > 5, "Clipped fighter"
    print(program, "passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("roms", type=Path)
    parser.add_argument("--builds", type=Path, default=Path("build"))
    parser.add_argument("--prefix", default="")
    parser.add_argument("--game", "--kof", help="check a single fighter, e.g. kof97")
    parser.add_argument("--fight-frame", type=int, help="override training start frame for --game")
    parser.add_argument("--state", type=Path, help="a save state in a fight (neogecomp-headless --match), for --game, "
                        "in place of the presses to one; --fight-frame is then its frame")
    options = parser.parse_args()
    cases = {
        "garou": (5600, range(1600, 3901, 40)),
        "lastbld2": (4900, range(2800, 3401, 60)),
        "lastblad": (4000, range(2900, 3261, 60)),
        "wakuwak7": (5600, range(1500, 3401, 40)),
        # (their order select comes after the characters')
        "kof99": (6900, range(1500, 4461, 40)),
        "kof2000": (7600, range(1500, 6001, 40)),
        "aof3": (3000, range(2480, 2681, 40)),
        "kizuna": (5750, [4440, 4560, 4680, 4800, *range(4980, 5181, 40)]),
        "samsh5sp": (4250, range(3080, 3241, 40)),
        "samsho2": (5000, range(3400, 4201, 20)),
        "samsho": (4280, range(1000, 3001, 100)),
        "samsho3": (4840, range(1000, 3001, 100)),
        "samsho4": (3560, [1960, 2060, 2330, 2400, 2590, 2690]),
        "samsho5": (4250, range(3080, 3241, 40)),
        "fatfury1": (2300, range(1000, 1901, 100)),
        "fatfury2": (3700, range(1000, 3001, 100)),
        "fatfursp": (5500, range(1000, 3001, 100)),
        "fatfury3": (3500, range(1000, 3001, 100)),
        "rbff1": (3750, range(1000, 3001, 100)),
        "rbffspec": (4000, range(1000, 3001, 100)),
        "rbff2": (4000, range(1000, 3001, 100)),
        "wh1": (6000, range(1000, 3001, 100)),
        "wh2": (6500, range(1000, 3001, 100)),
        "wh2j": (6500, range(1000, 3001, 100)),
        "whp": (5200, range(1000, 3001, 100)),
        "aof": (2700, range(1000, 3001, 100)),
        "aof2": (4000, range(1000, 3001, 100)),
        "savagere": (5250, range(1000, 3001, 100)),
        "doubledr": (4500, range(1000, 3001, 100)),
        "aodk": (5500, range(1000, 3001, 100)),
        "ninjamas": (3500, range(1000, 3001, 100)),
        "kabukikl": (3500, range(1000, 3001, 100)),
        "galaxyfg": (5500, range(1000, 3001, 100)),
        "karnovr": (3500, range(1000, 3001, 100)),
    }
    with tempfile.TemporaryDirectory() as temp:
        for game in ([options.game] if options.game else ("garou", "lastbld2", "lastblad", "wakuwak7")):
            frame = options.fight_frame or (7400 if game == "kof97" else 5600)
            start, choose = cases.get(game, (frame, range(1500, frame-1100, 40)))
            check(game, options.fight_frame or start, choose, Path(temp), options)
