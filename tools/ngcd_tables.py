#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#
# Writes games/<id>/src/ngcd.h, a game's Neo Geo CD soundtrack (runtime/game.h, CdSoundtrack), from the titles of
# strygo's NG+ kit (https://arcadepatches.com/ng-plus/, the kit's builder/titles/<set>/): the disc its music comes
# from (its audio tracks' lengths and CRC32s), which music command plays which track (looping or once), each looping
# track's loop points and how the loop is joined, and the music's volume.
#
#   tools/ngcd_tables.py KIT_FOLDER
#
# Only the games neogecomp has (games/<set>/) are written; a game whose music is another's has that one's (ALSO).
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
GAMES = os.path.join(HERE, "..", "games")
# (KOF '94 Team Edit is KOF '94 with its teams changed: its music is that game's, command for command)
ALSO = {"kof94": ["kof94te"]}


def rows(path):
    with open(path, encoding="utf-8") as f:
        lines = [l.rstrip("\n") for l in f if l.strip()]
    head = lines[0].split("\t")
    for line in lines[1:]:
        cells = line.split("\t")
        cells += [""] * (len(head) - len(cells))
        yield dict(zip(head, cells))


def c_string(text):
    return '"' + text.replace("\\", "\\\\").replace('"', '\\"') + '"'


def header(folder, title):
    tracks = title["disc"]["tracks"]
    out = []
    w = out.append
    w("// SPDX-License-Identifier: GPL-3.0-only")
    w("// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.")
    w(f"// {title['title']}: its Neo Geo CD version's soundtrack (runtime/game.h, CdSoundtrack; port/ngcd_soundtrack.h).")
    w("// Written by tools/ngcd_tables.py from strygo's NG+ 1.1 (https://arcadepatches.com/ng-plus/): which track of the")
    w("// disc each music command plays, the tracks' loop points and how each loop is joined, and the disc's checksums.")
    w("#pragma once")
    w("")
    w('#include "../../../runtime/game.h"')
    w("")
    w("namespace neogecomp {")
    w("")
    w("inline CdSoundtrack GameCdSoundtrack() {")
    w("    using Join = CdSoundtrack::Join;")
    w("    CdSoundtrack cd;")
    w(f"    cd.disc = {c_string(title['disc']['name'])};")
    w("    cd.tracks = {")
    for number in sorted(tracks, key=int):
        t = tracks[number]
        w(f"        {{{int(number)}, {t['frames']}u, 0x{t['crc32']}u}},")
    w("    };")
    w("    cd.songs = {")
    for r in rows(os.path.join(folder, "triggers.tsv")):
        if r["mode"] == "stop" or int(r["track"]) == 0:
            continue  # (the stop command: the machine's own, machine/soundtrack.h)
        assert r["mode"] in ("loop", "once"), r
        w(f"        {{0x{int(r['cmd'], 16):02X}, {int(r['track'])}, {'true' if r['mode'] == 'once' else 'false'}}},")
    w("    };")
    w("    cd.loops = {")
    for r in rows(os.path.join(folder, "loops.tsv")):
        crossfade = r.get("crossfade", "") != "0"
        tail = r.get("tail", "")
        shift = 0
        if not crossfade:
            join = "Cut"
        elif tail == "":
            join = "Blend"
        elif tail == "match":
            join = "Match"
        else:
            assert tail.startswith("align:"), r
            join, shift = "Copy", int(tail.split(":")[1])
        w(f"        {{{int(r['track'])}, {int(r['loop_start'])}u, {int(r['loop_end'])}u, Join::{join}, {shift}}},")
    w("    };")
    w(f"    cd.volume = {round(int(title.get('trigger_gain', 127)) * 100 / 127)};")
    w(f"    cd.blend = {float(title.get('crossfade_seconds', 1.0))}f;")
    w("    return cd;")
    w("}")
    w("")
    w("} // namespace neogecomp")
    return "\n".join(out) + "\n"


def main():
    kit = sys.argv[1]
    titles = os.path.join(kit, "builder", "titles")
    if not os.path.isdir(titles):
        titles = kit
    written = []
    for name in sorted(os.listdir(titles)):
        targets = [g for g in [name] + ALSO.get(name, []) if os.path.isdir(os.path.join(GAMES, g))]
        if not targets:
            continue
        folder = os.path.join(titles, name)
        title = json.load(open(os.path.join(folder, "title.json"), encoding="utf-8"))
        text = header(folder, title)
        for g in targets:
            with open(os.path.join(GAMES, g, "src", "ngcd.h"), "w", encoding="utf-8") as f:
                f.write(text)
            written.append(g)
    print(" ".join(written))


main()
