#!/bin/bash
# tools/audio/app/build.sh — headless build of the APP's core path (Rush2049-Mac gcb.c, read
# only) + the library the app links, for the audio lane's race-path checks (docs/063 sec. 12).
# The app's own scripts/build_gamecore.sh writes into Rush2049-Mac/.gamecore; this runs the
# same merge with the output redirected into $GC_BUILD_DIR/appout (nothing in the app tree
# is written).
#   tools/audio/app/build.sh            -> $GC_BUILD_DIR/appaudio/appaudio
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
GC="$ROOT/gamecore"
APP="$ROOT/Rush2049-Mac"
export GC_BUILD_DIR="${GC_BUILD_DIR:-/tmp/audio-build6}"
B="$GC_BUILD_DIR"
O="$B/appaudio"; mkdir -p "$O"
# the app's merge script with its output directory redirected
sed -e "s#^APP=.*#APP=\"$APP\"#" -e "s#^OUT=.*#OUT=\"$B/appout\"#" "$APP/scripts/build_gamecore.sh" > "$O/build_gamecore.sh"
bash "$O/build_gamecore.sh" >&2
CF="-O2 -g -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w"
INC="-I$APP/Sources/GameCoreBridge/include -I$GC -I$GC/core -I$GC/ported/rt -I$GC/ported"
cc $CF $INC -o "$O/appaudio" "$HERE/appaudio.c" "$APP/Sources/GameCoreBridge/gcb.c" "$B/appout/libgamecore_app.a" -lz -lm -lpthread
echo "$O/appaudio"
