#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of neogecomp; after cps2recomp's.
#
# Release build for macOS (Apple silicon and Intel in one program, macOS 13 and later): build/release/
# Neogecomp-macOS.zip holding Neogecomp.app (the launcher, with every game's program beside it), and
# update-macos.txt, its manifest for the launcher's updates (lib.sh). Needs the translated code of each game, made
# from the builder's own ROM sets (lib.sh), and librashader (tools/librashader.sh, Rust: the Display page's shaders). SDL 3 is built in. The app is signed ad hoc and not notarized, so Gatekeeper
# warns the first time it is opened. Every game's program is started with its ROM set before the zip is made
# (lib.sh: ROMS=folder, ../neogeo-roms by default).
set -eu
. "$(dirname "$0")/lib.sh"
BUILD="$ROOT/build/release-macos"
# (MAC_ARCHS=arm64: Apple silicon alone, for CI's pull requests, which are not releases)
ARCH="-DCMAKE_OSX_DEPLOYMENT_TARGET=13.0 -DCMAKE_OSX_ARCHITECTURES=${MAC_ARCHS:-arm64;x86_64}"
sdl_static "macos-$(echo "${MAC_ARCHS:-arm64;x86_64}" | tr ';' '-')" $ARCH
# (SDL3_DIR: never Homebrew's SDL, which is one processor's and a library the app would need beside it)
SDL3="$DEPS/sdl-macos-$(echo "${MAC_ARCHS:-arm64;x86_64}" | tr ';' '-')/lib/cmake/SDL3"
build_programs "$BUILD" $ARCH -DSDL3_DIR="$SDL3"

APP="$OUT/$NAME.app"
rm -rf "$APP" && mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources" "$APP/Contents/Frameworks"
copy_programs "$BUILD" "$APP/Contents/MacOS" ""
# (all their names: the programs with them stay in build/release-macos/, but for LEAN=1, for a crash report's addresses)
for binary in "$APP/Contents/MacOS/"*; do strip "$binary"; done
sed -e "s/@VERSION@/$VERSION/g" -e "s/@NAME@/$NAME/g" -e "s/@APP_ID@/$APP_ID/g" -e "s/@EXE@/$EXE-launcher/g" \
    "$ROOT/tools/release/Info.plist" > "$APP/Contents/Info.plist"
add_notices "$APP/Contents/Resources" "$BUILD/launcher"
add_librashader "$APP/Contents/Frameworks" librashader.dylib "$APP/Contents/Resources" "$APP/Contents/Resources/licenses"
# (the launcher's Tools: the scene diorama, tools/diorama)
[ ! -f "$ROOT/tools/diorama/diorama.html" ] || cp "$ROOT/tools/diorama/diorama.html" "$APP/Contents/Resources/"
cp "$ROOT/assets/icon/icon.icns" "$APP/Contents/Resources/" # (Info.plist's CFBundleIconFile)
codesign --force --deep -s - "$APP"

for binary in "$APP/Contents/MacOS/"* "$APP/Contents/Frameworks/"*; do
    if otool -L "$binary" | grep -q '/opt/homebrew\|/usr/local\|libSDL3'; then
        echo "error: $binary links a library outside macOS:" >&2
        otool -L "$binary" >&2
        exit 1
    fi
    for arch in $(echo "${MAC_ARCHS:-arm64;x86_64}" | tr ';' ' '); do
        lipo "$binary" -verify_arch "$arch" || { echo "error: $binary has no $arch code" >&2; exit 1; }
    done
done
check_programs_start "$APP/Contents/MacOS"
rm -f "$OUT/$ARCHIVE-macOS.zip"
# (7-Zip's strongest deflate where it is there, brew install sevenzip: some 3% smaller than ditto's, and unpacked by the same)
if command -v 7zz >/dev/null; then
    (cd "$OUT" && 7zz a -tzip -mm=Deflate -mx=9 -mfb=258 -mpass=8 "$ARCHIVE-macOS.zip" "$NAME.app" >/dev/null)
else
    (cd "$OUT" && ditto -c -k --norsrc --noextattr --keepParent "$NAME.app" "$ARCHIVE-macOS.zip")
fi
# (GitHub takes no file of 2 GiB or more in a release)
size=$(wc -c < "$OUT/$ARCHIVE-macOS.zip" | tr -d ' ')
[ "$size" -lt 2147483648 ] || { echo "error: $ARCHIVE-macOS.zip is $size bytes: GitHub's limit is 2147483647" >&2; exit 1; }
update_files macos "$APP" "$OUT/$ARCHIVE-macOS.zip"
[ "${LEAN:-}" != 1 ] || rm -rf "$APP" # (no room for the app twice: the check unpacks the archive)
check_archive "$OUT/$ARCHIVE-macOS.zip"
echo "wrote $OUT/$ARCHIVE-macOS.zip"
