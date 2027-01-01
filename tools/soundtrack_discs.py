#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#
# The discs the games' soundtracks are made from, all together, from games/*/src/{ngcd,saturn,ps2}.h and games/*/game.cfg:
#   runtime/soundtrack_discs.inc   how each is known in a folder of discs (port/disc_scan.cpp)
#   dat/CustomSoundtrack.dat       a ROM manager's list of them (Logiqx XML), with Redump's checksums
#
#   tools/soundtrack_discs.py --redump FOLDER   write both (FOLDER: Redump's .dat files of the Neo Geo CD, the Saturn and the
#                                               PlayStation 2, unpacked; redump.org/downloads)
#   tools/soundtrack_discs.py                   write the .inc alone (a game's table changed, no new disc)
#   tools/soundtrack_discs.py --check           only say whether both are as the games have them (CI)
import argparse
import glob
import html
import os
import re
import sys
from xml.sax.saxutils import quoteattr

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
INC = os.path.join(ROOT, "runtime", "soundtrack_discs.inc")
DAT = os.path.join(ROOT, "dat", "CustomSoundtrack.dat")
# Redump's name now, where it isn't the one the games have
REDUMP_NAMES = {
    "Bakumatsu Roman Dainimaku - Gekka no Kenshi - Tsuki ni Saku Hana, Chiri Yuku Hana ~ The Last Blade 2 (Japan) (En,Ja,Es,Pt)":
        "Bakumatsu Roman Daini Maku - Gekka no Kenshi - Tsuki ni Saku Hana, Chiri Yuku Hana ~ The Last Blade 2 (Japan) (En,Ja,Es,Pt)",
    "Metal Slug - Super Vehicle-001 (Japan)": "Metal Slug - Super Vehicle-001 (Japan) (Rev A)",
    "NeoGeo Online Collection Vol. 1: Garou - Mark of the Wolves": "NeoGeo Online Collection Vol. 1 - Garou - Mark of the Wolves (Japan)",
    "NeoGeo Online Collection Vol. 2: Bakumatsu Roman - Gekka no Kenshi 1, 2":
        "NeoGeo Online Collection Vol. 2 - Bakumatsu Roman - Gekka no Kenshi 1, 2 (Japan) (En,Ja,Es,Pt)",
    "NeoGeo Online Collection Vol. 3: The King of Fighters - Orochi-hen":
        "NeoGeo Online Collection Vol. 3 - The King of Fighters - Orochi (Japan) (En,Ja,Es,Pt)",
    "NeoGeo Online Collection Vol. 7: The King of Fighters - NESTS-hen":
        "NeoGeo Online Collection Vol. 7 - The King of Fighters - Nests (Japan) (En,Ja,Es,Pt)",
}


def read(path):
    with open(path, encoding="utf-8") as f:
        return f.read()


def fail(text):
    sys.exit("soundtrack_discs.py: " + text)


# {name: {"system", "tracks": {number: sectors}, "archives": [..]}}, by name
def discs():
    found = {}
    for path in sorted(glob.glob(os.path.join(ROOT, "games", "*", "src", "*.h"))):
        if os.path.basename(path) not in ("ngcd.h", "saturn.h", "ps2.h"):
            continue
        text = read(path)
        if os.path.basename(path) == "ps2.h":
            name = re.search(r'ps2\.disc = "([^"]+)"', text).group(1)
            disc = found.setdefault(name, {"system": "PlayStation 2", "tracks": {}, "archives": []})
            disc["archives"].append(re.search(r'ps2\.archive = "([^"]+)"', text).group(1))
            continue
        name = re.search(r'cd\.disc = "([^"]+)"', text).group(1)
        system = re.search(r'cd\.system = "([^"]+)"', text)
        block = re.search(r"cd\.tracks = \{(.*?)\n    \};", text, re.S).group(1)
        tracks = {}
        for number, samples in re.findall(r"\{(\d+), (\d+)u?,", block):
            if int(samples) % 588:
                fail("%s: track %s is no whole number of sectors" % (path, number))
            tracks[int(number)] = int(samples) // 588
        if not tracks:
            fail("%s: no tracks read" % path)
        disc = found.setdefault(name, {"system": system.group(1) if system else "Neo Geo CD", "tracks": {}, "archives": []})
        disc["tracks"].update(tracks)
    # (every disc a game's page names is one of them, and the other way round)
    named = set()
    for path in glob.glob(os.path.join(ROOT, "games", "*", "game.cfg")):
        for key, value in re.findall(r"^(cd_soundtrack|ps2_soundtrack) = (.+)$", read(path), re.M):
            named.add(value.strip())
    if named != set(found):
        fail("game.cfg and the tables name other discs: %s" % sorted(named ^ set(found)))
    return dict(sorted(found.items()))


def table(found):
    lines = ["// SPDX-License-Identifier: GPL-3.0-only",
             "// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.",
             "// Made by tools/soundtrack_discs.py from games/*/src/{ngcd,saturn,ps2}.h: change those, not this.",
             "// Each disc: its system, its name, its music tracks (number, sectors), the files on it that hold the music."]
    for name, disc in found.items():
        tracks = ", ".join("{%d, %d}" % one for one in sorted(disc["tracks"].items()))
        archives = ", ".join('"%s"' % one for one in sorted(set(disc["archives"])))
        lines.append('{"%s", "%s", {%s}, {%s}},' % (disc["system"], name, tracks, archives))
    return "\n".join(lines) + "\n"


def dat(found, folder):
    games = {}
    for path in glob.glob(os.path.join(folder, "**", "*.dat"), recursive=True):
        text = read(path)
        system = re.search(r"<name>([^<]*)</name>", text).group(1)
        for name, body in re.findall(r'<game name="([^"]*)"[^>]*>(.*?)</game>', text, re.S):
            games[(system, html.unescape(name))] = re.findall(r"<rom ([^>]*?)/?>", body)
    systems = {"Neo Geo CD": "SNK - Neo Geo CD", "Sega Saturn": "Sega - Saturn", "PlayStation 2": "Sony - PlayStation 2"}
    out = ['<?xml version="1.0" encoding="UTF-8"?>',
           '<!DOCTYPE datafile PUBLIC "-//Logiqx//DTD ROM Management Datafile//EN" "http://www.logiqx.com/Dats/datafile.dtd">',
           "<!-- Made by tools/soundtrack_discs.py; the checksums are Redump's (redump.org). -->",
           "<datafile>", "\t<header>", "\t\t<name>Neogecomp - Custom soundtrack discs</name>",
           "\t\t<description>The discs Neogecomp makes arranged soundtracks from</description>",
           "\t\t<author>neogecomp, redump.org</author>", "\t\t<homepage>https://github.com/tmcleroy/neogecomp</homepage>", "\t</header>"]
    for name, disc in found.items():
        theirs = REDUMP_NAMES.get(name, name)
        system = systems[disc["system"]]
        if (system, theirs) not in games:
            fail("Redump's %s list has no %s: add its name now to REDUMP_NAMES" % (system, theirs))
        roms = [dict((k, html.unescape(v)) for k, v in re.findall(r'(\w+)="([^"]*)"', one)) for one in games[(system, theirs)]]
        # (the same disc as the games': each track as long as theirs, but for the pause Redump's files begin with)
        sizes = {int(m.group(1)): int(rom["size"]) // 2352 for rom in roms for m in [re.search(r"\(Track (\d+)\)", rom["name"])] if m}
        for number, sectors in disc["tracks"].items():
            pause = sizes.get(number, 0) - sectors
            if not 0 <= pause <= 1000:
                fail("%s: Redump's track %d isn't the games' (%d sectors more)" % (theirs, number, pause))
        out += ["\t<game name=%s>" % quoteattr(theirs), "\t\t<category>%s</category>" % disc["system"],
                "\t\t<description>%s</description>" % html.escape(theirs, quote=False)]
        for rom in roms:
            out.append("\t\t<rom " + " ".join("%s=%s" % (k, quoteattr(rom[k])) for k in ("name", "size", "crc", "sha1")) + "/>")
        out.append("\t</game>")
    return "\n".join(out + ["</datafile>"]) + "\n"


def main():
    args = argparse.ArgumentParser()
    args.add_argument("--redump")
    args.add_argument("--check", action="store_true")
    args = args.parse_args()
    found = discs()
    if args.check:
        if read(INC) != table(found):
            fail("runtime/soundtrack_discs.inc is not as the games have it: run tools/soundtrack_discs.py")
        listed = {html.unescape(n) for n in re.findall(r'<game name="([^"]*)"', read(DAT))}
        if listed != {REDUMP_NAMES.get(n, n) for n in found}:
            fail("dat/CustomSoundtrack.dat lists other discs: run tools/soundtrack_discs.py --redump FOLDER")
        print("soundtrack_discs.py: %d discs, as the games have them" % len(found))
        return
    with open(INC, "w", encoding="utf-8", newline="\n") as f:
        f.write(table(found))
    if args.redump:
        text = dat(found, args.redump)
        with open(DAT, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
    print("soundtrack_discs.py: %d discs" % len(found))


if __name__ == "__main__":
    main()
