#!/bin/bash
# tools/xtrack/drive_cmp.sh — build + run tools/xtrack/drive_cmp.c.
#   tools/xtrack/drive_cmp.sh VENUE TICKS STEER variant...      (variant: real | path/to/road.bin)
# Builds the app's library into $GC_BUILD_DIR (tools/gate/gcb_tool.sh) and links the tool with gcb.c.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/../gate/gcb_tool.sh"
B="$GC_BUILD_DIR/drive"; mkdir -p "$B"
gcb_tool_build "$B/drive_cmp" -I"$HERE/../gate" "$HERE/drive_cmp.c"
export PP_STUB_QUIET=1
exec "$B/drive_cmp" "$GCT_RES" "$@"
