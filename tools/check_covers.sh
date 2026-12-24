#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
# Each game's cover (game.cfg's cover =) is there to download, under the name the launcher asks for it by
# (launcher/src/description.cpp's covers_url: libretro's Neo Geo boxarts, the file named as theirs is).
#   tools/check_covers.sh
cd "$(dirname "$0")/.."
URL=$(sed -n 's/.*c.covers_url = "\([^"]*\)".*/\1/p' launcher/src/description.cpp)
fail=0
for cfg in games/*/game.cfg; do
    g=$(basename "$(dirname "$cfg")")
    name=$(sed -n 's/^cover = //p' "$cfg")
    [ -n "$name" ] || { echo "$g: no cover named"; fail=1; continue; }
    # (one named by its whole address is from there, as the launcher takes it: recomp-common's covers.cpp)
    case "$name" in
    http*) url="${name%/*}/" file="${name##*/}" ;;
    *) url="$URL" file="$name.png" ;;
    esac
    code=$(curl -s -o /dev/null -I -w '%{http_code}' "$url$(python3 -c 'import sys, urllib.parse; print(urllib.parse.quote(sys.argv[1]))' "$file")")
    if [ "$code" = 200 ]; then echo "$g: ok: $name"; else echo "$g: FAIL ($code): $name"; fail=1; fi
done
exit $fail
