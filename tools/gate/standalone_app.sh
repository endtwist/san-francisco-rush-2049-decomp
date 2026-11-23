#!/bin/bash
# tools/gate/standalone_app.sh — build the app's library (Rush2049-Mac/scripts/build_gamecore.sh with its output redirected into $GC_BUILD_DIR,
# tools/gate/gcb_tool.sh) and tools/gate/standalone_app.c against it + GameCoreBridge/gcb.c, then run it.
#   tools/gate/standalone_app.sh [--nobuild] ARGS...      (ARGS: see standalone_app.c; --resources defaults
#                                                           to $RUSH_RESOURCES, else Rush2049-Mac/Resources)
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/gcb_tool.sh"
OUT="$GC_BUILD_DIR/standalone"; mkdir -p "$OUT"
if [ "${1:-}" = "--nobuild" ]; then shift; GCT_NOLIB=1; fi
gcb_tool_build "$OUT/standalone_app" -I"$HERE" "$HERE/standalone_app.c"
export PP_STUB_QUIET=1
exec "$OUT/standalone_app" --resources "$GCT_RES" "$@"
