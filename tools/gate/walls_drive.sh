#!/bin/bash
# tools/gate/walls_drive.sh — build + run tools/gate/walls_drive.c ( P7).
#   tools/gate/walls_drive.sh                  the five venues, 900 ticks each
#   ONLY=stunt1 tools/gate/walls_drive.sh      one venue (battle1, battle4, obstacle1, stunt1, track2)
# Builds the app's library into $GC_BUILD_DIR (tools/gate/gcb_tool.sh; default /tmp/gcb-tools-build-game).
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/gcb_tool.sh"
B="$GC_BUILD_DIR/gate"; mkdir -p "$B"
gcb_tool_build "$B/walls_drive" -I"$HERE" "$HERE/walls_drive.c"
export PP_STUB_QUIET=1
exec "$B/walls_drive" "$GCT_RES" "$@"
