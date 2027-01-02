#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
#
# The look in a folder of discs (port/disc_scan.cpp), on made-up discs of silence and empty files: every disc of
# runtime/soundtrack_discs.inc is found and told from the others, whatever it is called, as a cue sheet with its tracks beside
# it, and some as a zip; another disc, a cue sheet with no tracks beside it and a zip that is no disc are not.
#   tools/check_disc_scan.py PROGRAM     (any game's)
import os
import re
import struct
import subprocess
import sys
import tempfile
import zipfile

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
SECTOR = 2048


def discs():
    with open(os.path.join(ROOT, "runtime", "soundtrack_discs.inc"), encoding="utf-8") as f:
        for line in f:
            m = re.match(r'\{"([^"]+)", "([^"]+)", \{(.*?)\}, \{([^{}]*)\}\},$', line)
            if m:
                yield m.group(2), {int(a): int(b) for a, b in re.findall(r"\{(\d+), (\d+)\}", m.group(3))}, re.findall(r'"([^"]+)"', m.group(4))


# A CD in `folder`: a file a track, each with a pause of 2 seconds first (INDEX 00), sparse
def write_cd(folder, name, tracks):
    os.makedirs(folder)
    lines = []
    for number in range(1, max(tracks) + 1):
        audio = number > 1
        file = "%s (Track %02d).bin" % (name, number)
        pause = 150 if audio else 0
        with open(os.path.join(folder, file), "wb") as f:
            f.truncate((tracks.get(number, 777) + pause) * 2352)
        lines += ['FILE "%s" BINARY' % file, "  TRACK %02d %s" % (number, "AUDIO" if audio else "MODE1/2352")]
        lines += ["    INDEX 00 00:00:00", "    INDEX 01 00:02:00"] if audio else ["    INDEX 01 00:00:00"]
    with open(os.path.join(folder, name + ".cue"), "w") as f:
        f.write("\n".join(lines) + "\n")


# An .iso with empty files at `paths`: each folder one sector of records
def iso(paths):
    folders = [()]
    for path in paths:
        parts = tuple(path.split("/"))
        for n in range(1, len(parts)):
            if parts[:n] not in folders:
                folders.append(parts[:n])
    place = {folder: 20 + i for i, folder in enumerate(folders)}

    def record(name, at, size, folder):
        body = struct.pack("<BBI4sI4s7sBBBHHB", 0, 0, at, struct.pack(">I", at), size, struct.pack(">I", size), b"\0" * 7, 2 if folder else 0,
                           0, 0, 1, 256, len(name)) + name
        body += b"\0" * (len(body) % 2)
        return bytes([len(body)]) + body[1:]

    image = bytearray(SECTOR * (20 + len(folders) + 1))
    head = b"\1CD001\1\0"
    image[16 * SECTOR:16 * SECTOR + len(head)] = head
    root = record(b"\0", place[()], SECTOR, True)
    image[16 * SECTOR + 156:16 * SECTOR + 156 + len(root)] = root
    for folder in folders:
        data = record(b"\0", place[folder], SECTOR, True) + record(b"\1", place[folder[:-1]], SECTOR, True)
        for other in folders:
            if other and other[:-1] == folder:
                data += record(other[-1].encode(), place[other], SECTOR, True)
        for path in paths:
            parts = tuple(path.split("/"))
            if parts[:-1] == folder:
                data += record(parts[-1].encode() + b";1", 20 + len(folders), 64, False)
        image[place[folder] * SECTOR:place[folder] * SECTOR + len(data)] = data
    return bytes(image)


# The discs of `some`, and the files that are none of them, looked for
def check(program, some):
    want = {}
    with tempfile.TemporaryDirectory() as top:
        for i, (name, tracks, files) in some:
            folder = os.path.join(top, "system %d" % (i % 3), "disc%02d é" % i)
            if files:
                os.makedirs(folder)
                if i % 2:
                    path = os.path.join(folder, "x.iso")
                    with open(path, "wb") as f:
                        f.write(iso(files))
                else:
                    path = os.path.join(folder, "x.zip")
                    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
                        z.writestr("x.iso", iso(files))
            else:
                write_cd(folder, "x%d" % i, tracks)
                path = os.path.join(folder, "x%d.cue" % i)
            want[name] = path
        write_cd(os.path.join(top, "another disc"), "other", {2: 1000, 3: 2000})
        with open(os.path.join(top, "no tracks.cue"), "w") as f:
            f.write('FILE "gone.bin" BINARY\n  TRACK 01 AUDIO\n    INDEX 01 00:00:00\n')
        with zipfile.ZipFile(os.path.join(top, "romset.zip"), "w") as z:
            z.writestr("a.rom", b"x")
        out = subprocess.run([program, "--soundtrack-discs-in", top], stdout=subprocess.PIPE, timeout=120)
        lines = [line.split("\t") for line in out.stdout.decode("utf-8").splitlines()]
    norm = lambda p: os.path.normcase(os.path.normpath(p))
    found = {line[1]: norm(line[2]) for line in lines if line[0] == "disc"}
    bad = [os.path.basename(line[1]) for line in lines if line[0] == "bad"]
    wrong = [name for name in want if found.get(name) != norm(want[name])]
    if out.returncode or wrong or len([l for l in lines if l[0] == "disc"]) != len(want) or bad != ["no tracks.cue"]:
        sys.exit("check_disc_scan: FAILED (exit %d): not found %s, bad %s" % (out.returncode, wrong[:5], bad))


def main():
    program = os.path.abspath(sys.argv[1])
    every = list(enumerate(discs()))
    for at in range(0, len(every), 8): # (a few at a time: where files can't be sparse, a disc is 600 MB)
        check(program, every[at:at + 8])
    if not every:
        sys.exit("check_disc_scan: FAILED: no discs listed")
    print("check_disc_scan: all %d discs found and told apart" % len(every))


if __name__ == "__main__":
    main()
