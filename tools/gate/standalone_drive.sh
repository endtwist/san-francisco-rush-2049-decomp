#!/bin/bash
# tools/gate/standalone_drive.sh [--nobuild] ARGS — build tools/gate/standalone_drive.c against the app's library (tools/gate/gcb_tool.sh) +
# GameCoreBridge/gcb.c and run it.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/gcb_tool.sh"
OUT="$GC_BUILD_DIR/standalone"; mkdir -p "$OUT"
if [ "${1:-}" = "--nobuild" ]; then shift; GCT_NOLIB=1; fi
gcb_tool_build "$OUT/standalone_drive" -I"$HERE" "$HERE/standalone_drive.c"
export PP_STUB_QUIET=${PP_STUB_QUIET:-1}
exec "$OUT/standalone_drive" --resources "$GCT_RES" "$@"
