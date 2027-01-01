#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of neogecomp; from cps2recomp: https://github.com/tmcleroy/cps2recomp
#
# Writes dat/neogecomp.dat (and runtime/rom_sha1.inc, the loader's list of the same SHA-1s): a ROM manager's list (Logiqx XML, as clrmamepro and ROMVault read it) of every ROM set the
# games play and of each file in it the port reads, with its size, CRC32 and SHA-1. games/*/game.cfg gives the sets
# (rom_set, rom_base, rom_changed, rom_layout, fix, sound_program), third_party/neogeo-launcher/cart_layouts.inc gives each cartridge's
# program, sprite and sample ROMs, and runtime/romset.cpp gives the board ROMs read from MAME's neogeo BIOS set. The
# sizes and SHA-1s come from the list as it is (a file it has already), else from MAME's own list (`mame -listxml`),
# else from the files themselves in a folder of ROM sets. A clone names its parent (cloneof, romof), and a file it
# shares with the parent names the parent's file (merge), as MAME's list does, so split, merged and non-merged sets
# all check.
#   tools/romdat.py [--roms FOLDER]             write dat/neogecomp.dat (FOLDER: where the sets are, ../neogeo-roms)
#   tools/romdat.py --out PATH [--version VER]  write the dat for VER (default: VERSION) to PATH, needing no MAME or ROMs
#   tools/romdat.py --check                     only say whether it is as the games list their sets, needing no MAME and no set (CI)
import glob
import hashlib
import os
import re
import subprocess
import sys
import xml.etree.ElementTree as ET
import zipfile
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)

OUT = os.path.join(ROOT, "dat", "neogecomp.dat")
INC = os.path.join(ROOT, "runtime", "rom_sha1.inc")
INC_HEAD = """// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Made by tools/romdat.py, with dat/neogecomp.dat: the CRC-32 and SHA-1 of every file the games' sets are read from
"""
HOME = "https://github.com/tmcleroy/neogecomp"


def default_version():
    with open(os.path.join(ROOT, "VERSION"), encoding="utf-8") as f:
        return f.read().strip()


def load_cfg(path):
    cfg = {}
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if not line or line.startswith("#") or "=" not in line:
                continue
            key, value = line.split("=", 1)
            cfg[key.strip()] = value.strip()
    return cfg


def cart_layouts():
    """third_party/neogeo-launcher/cart_layouts.inc -> {set_name: [(file, crc), ...]}"""
    with open(os.path.join(ROOT, "third_party", "neogeo-launcher", "cart_layouts.inc"), encoding="utf-8") as f:
        text = f.read()
    loads = [(m.group(1), m.group(2).lower().zfill(8))
             for m in re.finditer(r'\{\s*"([^"]+)",\s*\d+,\s*0x[0-9a-fA-F]+,\s*0x[0-9a-fA-F]+,\s*0x[0-9a-fA-F]+,\s*0x([0-9a-fA-F]+)\s*\}', text)]
    out = {}
    for m in re.finditer(r'\{\s*"([^"]+)",\s*\{[^}]+\},\s*(\d+),\s*(\d+)\s*\}', text):
        name, first, count = m.group(1), int(m.group(2)), int(m.group(3))
        seen = []
        for file_, crc in loads[first:first + count]:
            if not any(f == file_ and c == crc for f, c in seen):
                seen.append((file_, crc))
        out[name] = seen
    if not out:
        sys.exit("romdat.py: third_party/neogeo-launcher/cart_layouts.inc no longer lists cart_layouts as this reads them")
    return out


def bios_files():
    """runtime/romset.cpp's BoardRom entries (from MAME's neogeo BIOS set): [(name, crc)]"""
    with open(os.path.join(ROOT, "runtime", "romset.cpp"), encoding="utf-8") as f:
        text = f.read()
    found = [(m.group(1), m.group(2).lower().zfill(8))
             for m in re.finditer(r'constexpr\s+BoardRom\s+\w+\s*\{\s*"([^"]+)",\s*0x([0-9a-fA-F]+),', text)]
    if not found:
        sys.exit("romdat.py: runtime/romset.cpp no longer lists BoardRom entries as this reads them")
    return found


def one_crc(text):
    """A CRC32 as game.cfg writes it, in lower case: "crc", or "crc/sha1" for a hack's file with the CRC32 of the original's,
    which stays so all through this program: the file is another one"""
    crc, slash, sha1 = text.lower().partition("/")
    return crc.zfill(8) + slash + sha1


def name_crc(text):
    """game.cfg's "name:crc ..." as (name, crc) pairs"""
    out = []
    for word in text.split():
        if ":" not in word:
            continue
        name, _, crc = word.partition(":")
        out.append((name, one_crc(crc)))
    return out


def sets():
    """Every set the games play: name -> {description, parent, author, released, bios, files: [(name, crc)]}"""
    layouts = cart_layouts()
    found = {
        "neogeo": {
            "description": "Neo Geo BIOS",
            "parent": "",
            "author": "",
            "mod": False,
            "released": "",
            "bios": "yes",
            "files": bios_files(),
        }
    }

    def add(name, description, parent, listed, author="", released="", mod=False):
        one = found.setdefault(name, {
            "description": description,
            "parent": parent,
            "author": author,
            "mod": mod,
            "released": released,
            "bios": "",
            "files": [],
        })
        for file_, crc in listed:
            same = [f for f in one["files"] if f[0] == file_]
            if same and same[0][1] != crc:
                sys.exit("romdat.py: set %s has two files %s, CRCs %s and %s" % (name, file_, same[0][1], crc))
            if not same:
                one["files"].append((file_, crc))

    for path in sorted(glob.glob(os.path.join(ROOT, "games", "*", "game.cfg"))):
        cfg = load_cfg(path)
        rom_set = cfg.get("rom_set", "")
        if not rom_set:
            continue
        # (a hack's set: the files of the game it is made from, rom_base, but for those it has its own of, rom_changed;
        # or a set whose layout is game.cfg's own, rom_layout: region:place:file:crc[:from:length] ...)
        base = cfg.get("rom_base", rom_set)
        if cfg.get("rom_layout"):
            layouts[rom_set] = []
            for word in cfg["rom_layout"].split():
                part = word.split(":")
                if (part[2], one_crc(part[3])) not in layouts[rom_set]:
                    layouts[rom_set].append((part[2], one_crc(part[3])))
            base = rom_set
        if base not in layouts:
            sys.exit("romdat.py: %s names %s, which is not in cart_layouts.inc" % (path, base))
        changed = {}
        for word in cfg.get("rom_changed", "").split():
            ours, _, theirs = word.partition("=")
            changed[name_crc(ours)[0][1]] = name_crc(theirs)[0]
        listed = [changed.get(crc.lower().zfill(8), (file_, crc)) for file_, crc in layouts[base]]
        for key in ("fix", "sound_program"):
            if cfg.get(key):
                listed += name_crc(cfg[key])
        parent = cfg.get("rom_parent", "neogeo")
        add(rom_set, cfg.get("rom_name", cfg.get("name", "")), parent, listed, mod=bool(cfg.get("mod_of")), author=cfg.get("mod_author", ""),
            released=cfg.get("released", ""))
    return found


def mame(names):
    """MAME's list of these sets: name -> {cloneof, romof, isbios, description, year, manufacturer, roms: [attrs]}"""
    out = {}
    try:
        have = {line.split()[0] for line in subprocess.run(["mame", "-listfull"], capture_output=True, text=True).stdout.splitlines()[1:]
                if line.strip()}
    except FileNotFoundError:
        return out
    ask = sorted(set(names) & have)
    for i in range(0, len(ask), 40):
        xml = subprocess.run(["mame", "-listxml", *ask[i:i + 40]], capture_output=True).stdout
        if not xml:
            continue
        for machine in ET.fromstring(xml).findall("machine"):
            out[machine.get("name")] = {
                "cloneof": machine.get("cloneof", ""),
                "romof": machine.get("romof", ""),
                "isbios": machine.get("isbios", ""),
                "description": machine.findtext("description", ""),
                "year": machine.findtext("year", ""),
                "manufacturer": machine.findtext("manufacturer", ""),
                "roms": [dict(rom.attrib) for rom in machine.iter("rom") if rom.get("crc")],
            }
    return out


def altered(name, crc, sha1):
    """The name one_crc gives a file of the list as it is: a hack's with the CRC32 of the original's has its SHA-1 in it"""
    return crc + "/" + sha1 if crc + "/" + sha1 in ALTERED.get(name, ()) else crc


# (set name -> its files' "crc/sha1"s: filled by build)
ALTERED = {}


def known():
    """What the list as it is already has, so --check and --out need neither MAME nor any ROM set"""
    out = {}
    if not os.path.exists(OUT):
        return out
    for game in ET.parse(OUT).getroot().findall("game"):
        out[game.get("name")] = {
            "cloneof": game.get("cloneof", ""),
            "romof": game.get("romof", ""),
            "isbios": game.get("isbios", ""),
            "description": game.findtext("description", ""),
            "year": game.findtext("year", ""),
            "manufacturer": game.findtext("manufacturer", ""),
            "roms": [dict(rom.attrib, crc=altered(game.get("name"), rom.get("crc"), rom.get("sha1"))) for rom in game.iter("rom")],
        }
    return out


def scan(folder, need):
    """Size and SHA-1 of files in folder (subfolders and zips) whose CRC32 is in need"""
    out = {}
    if not need or not os.path.isdir(folder):
        return out
    crcs = {crc[:8] for crc in need}

    def take(data):
        crc = "%08x" % (zlib.crc32(data) & 0xFFFFFFFF)
        sha1 = hashlib.sha1(data).hexdigest()
        for one in (crc, crc + "/" + sha1):
            if one in need and one not in out:
                out[one] = (str(len(data)), sha1)

    for root, _, names in os.walk(folder):
        for name in sorted(names):
            path = os.path.join(root, name)
            if name.lower().endswith(".zip"):
                try:
                    with zipfile.ZipFile(path) as z:
                        for info in z.infolist():
                            if not info.is_dir() and ("%08x" % info.CRC) in crcs:
                                take(z.read(info))
                except zipfile.BadZipFile:
                    pass
            elif os.path.isfile(path):
                with open(path, "rb") as f:
                    take(f.read())
    return out


def esc(text):
    return text.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;").replace('"', "&quot;")


def build(check, roms, version):
    found = sets()
    ALTERED.update({name: {crc for _, crc in one["files"] if "/" in crc} for name, one in found.items()})
    listed = {} if check else mame(set(found))
    # (the parents MAME names that no game here plays)
    more = {m["cloneof"] for m in listed.values() if m["cloneof"] and m["cloneof"] not in listed}
    if more:
        listed.update(mame(more))
    # (the sets MAME did not give, as the list has them from before)
    for name, machine in known().items():
        listed.setdefault(name, machine)
    hashes = {}
    parents = {}
    for name, one in found.items():
        if one["bios"]:
            one["cloneof"] = ""
            one["romof"] = ""
            continue
        # (a hack, which MAME does not list: a clone of the game it is made from, its set's first parent)
        if one["mod"]:
            one["cloneof"] = one["romof"] = one["parent"].split()[0]
            continue
        machine = listed.get(name, {})
        cloneof = machine.get("cloneof", "")
        if cloneof == name:
            cloneof = ""
        one["cloneof"] = cloneof
        one["romof"] = cloneof or machine.get("romof") or one["parent"]
        if one["romof"] == name:
            one["romof"] = ""
        if cloneof and cloneof not in found:
            parents.setdefault(cloneof, [])
    for name, one in found.items():
        for attrs in listed.get(name, {}).get("roms", []):
            if attrs.get("size") and attrs.get("sha1"):
                hashes.setdefault(attrs["crc"], (attrs["size"], attrs["sha1"]))
    for parent in parents:
        machine = listed.get(parent)
        if not machine:
            sys.exit("romdat.py: %s, a parent set, is not in MAME's list or the list as it is: run with MAME" % parent)
        shared = {crc for name, one in found.items() if one["cloneof"] == parent for _, crc in one["files"]}
        found[parent] = {
            "description": machine["description"],
            "parent": "neogeo",
            "cloneof": "",
            "romof": "neogeo",
            "author": "",
            "mod": False,
            "released": "",
            "bios": "",
            "files": [(attrs["name"], attrs["crc"]) for attrs in machine["roms"] if attrs["crc"] in shared],
        }
        for attrs in machine["roms"]:
            if attrs.get("size") and attrs.get("sha1"):
                hashes.setdefault(attrs["crc"], (attrs["size"], attrs["sha1"]))
    # (a file is named as MAME names it in that set, where cart_layouts.inc or game.cfg differs)
    for name, one in found.items():
        if one["mod"]:
            continue
        named = {}
        for attrs in listed.get(name, {}).get("roms", []):
            named.setdefault(attrs["crc"], []).append(attrs["name"])
        cfg_names = {file for file, _ in one["files"]}
        taken, files_ = set(), []
        for file, crc in one["files"]:
            if file not in named.get(crc, [file]):
                file = next((other for other in named[crc] if other not in taken and other not in cfg_names), file)
            taken.add(file)
            files_.append((file, crc))
        one["files"] = files_
    missing = {crc for one in found.values() for _, crc in one["files"] if crc not in hashes}
    if missing and not check:
        for crc, value in scan(roms, missing).items():
            hashes[crc] = value
        missing -= set(hashes)
    if missing:
        sets_ = sorted({name for name, one in found.items() for _, crc in one["files"] if crc in missing})
        sys.exit("romdat.py: no size or SHA-1 for %d files (sets %s): run tools/romdat.py with MAME, and the sets in "
                 "--roms FOLDER" % (len(missing), ", ".join(sets_)))

    lines = ['<?xml version="1.0" encoding="UTF-8"?>',
             '<!DOCTYPE datafile PUBLIC "-//Logiqx//DTD ROM Management Datafile//EN" "http://www.logiqx.com/Dats/datafile.dtd">',
             "<!-- Made by tools/romdat.py from games/*/game.cfg, runtime/romset.cpp and third_party/neogeo-launcher/cart_layouts.inc: change those, not this. -->",
             "<datafile>", "\t<header>", "\t\t<name>Neogecomp</name>",
             "\t\t<description>Neogecomp: the ROM sets its games play, and the files it reads of each</description>",
             "\t\t<version>%s</version>" % esc(version),
             "\t\t<author>tmcleroy</author>",
             "\t\t<homepage>%s</homepage>" % HOME, "\t\t<url>%s</url>" % HOME, "\t</header>"]
    for name in sorted(found):
        one = found[name]
        machine = listed.get(name, {})
        head = '\t<game name="%s"' % esc(name)
        if one["bios"]:
            head += ' isbios="yes"'
        if one["cloneof"]:
            head += ' cloneof="%s"' % esc(one["cloneof"])
        if one["romof"]:
            head += ' romof="%s"' % esc(one["romof"])
        lines.append(head + ">")
        description = one["description"] if one["mod"] else machine.get("description") or one["description"]
        lines.append("\t\t<description>%s</description>" % esc(description))
        year = machine.get("year", "") or one["released"][:4]
        maker = machine.get("manufacturer") or one["author"]
        if year:
            lines.append("\t\t<year>%s</year>" % esc(year))
        if maker:
            lines.append("\t\t<manufacturer>%s</manufacturer>" % esc(maker))
        theirs = found.get(one["cloneof"], {}).get("files", []) if one["cloneof"] else []
        for file, crc in one["files"]:
            size, sha1 = hashes[crc]
            rom = '\t\t<rom name="%s"' % esc(file)
            same = [f for f, c in theirs if c == crc]
            if same:
                rom += ' merge="%s"' % esc(file if file in same else same[0])
            lines.append(rom + ' size="%s" crc="%s" sha1="%s"/>' % (size, crc[:8], sha1))
        lines.append("\t</game>")
    lines.append("</datafile>")
    # (the loader's list, runtime/romset.cpp: the SHA-1 of each CRC32, but for the hacks' files whose game.cfg has it)
    sums = sorted({(crc, hashes[crc][1]) for one in found.values() for _, crc in one["files"] if "/" not in crc})
    inc = "".join('{0x%s, "%s"},\n' % one for one in sums)
    return "\n".join(lines) + "\n", len(found), sum(len(one["files"]) for one in found.values()), INC_HEAD + inc


def main():
    args = sys.argv[1:]
    check = "--check" in args
    roms = os.path.join(ROOT, "..", "neogeo-roms")
    if "--roms" in args:
        roms = args[args.index("--roms") + 1]
    out = args[args.index("--out") + 1] if "--out" in args else None
    version = args[args.index("--version") + 1] if "--version" in args else default_version()
    text, count, total, inc = build(check or bool(out), roms, version)
    if out:
        parent = os.path.dirname(os.path.abspath(out))
        if parent:
            os.makedirs(parent, exist_ok=True)
        with open(out, "w", encoding="utf-8") as f:
            f.write(text)
        return
    if check:
        for path, wanted in ((OUT, text), (INC, inc)):
            try:
                with open(path, encoding="utf-8") as f:
                    same = f.read() == wanted
            except OSError:
                same = False
            if not same:
                sys.exit("romdat.py: %s is not as the games list their sets: run tools/romdat.py" % os.path.relpath(path, ROOT))
        print("romdat.py: dat/neogecomp.dat is as the games list their sets")
        return
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w", encoding="utf-8") as f:
        f.write(text)
    with open(INC, "w", encoding="utf-8") as f:
        f.write(inc)
    print("romdat.py: wrote dat/neogecomp.dat, %d sets, %d files" % (count, total))


main()
