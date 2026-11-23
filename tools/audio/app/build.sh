#!/bin/bash
# tools/audio/app/build.sh — headless build of the APP's core path (Rush2049-Mac gcb.c, read
# only) + the library the app links, for the audio lane's race-path checks.
# The app's own scripts/build_gamecore.sh writes into Rush2049-Mac/.gamecore; tools/gate/gcb_tool.sh runs the same merge
# with the output redirected into $GC_BUILD_DIR/appout (nothing in the app tree is written).
#   tools/audio/app/build.sh            -> $GC_BUILD_DIR/appaudio/appaudio
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
export GC_BUILD_DIR="${GC_BUILD_DIR:-/tmp/audio-build6}"
. "$HERE/../../gate/gcb_tool.sh"
O="$GC_BUILD_DIR/appaudio"; mkdir -p "$O"
gcb_tool_build "$O/appaudio" -I"$HERE/../../gate" "$HERE/appaudio.c" >&2
echo "$O/appaudio"
