#!/bin/bash
# DEV-ONLY: build + run tools/xtrack/proto_drive.c (RUSH_XTRACK prototype headless check). Same build as drive_cmp.sh.
#   tools/xtrack/proto_drive.sh TICKS road.bin|real
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/../gate/gcb_tool.sh"
B="$GC_BUILD_DIR/proto"; mkdir -p "$B"
gcb_tool_build "$B/proto_drive" -I"$HERE/../gate" "$HERE/proto_drive.c"
export PP_STUB_QUIET=1
exec "$B/proto_drive" "$GCT_RES" "$@"
