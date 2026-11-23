#!/bin/bash
# tools/gate/crash_render.sh SHOTDIR — DEVELOPMENT / verification: the 'drop' wreck on the game's own start (tools/gate/crash_drive.c: boot quick
# start, HLE live on), the live frames 25 / 55 ticks after the crash rendered offscreen by tools/render/rhle_render (the app's RenderHLE) to
# SHOTDIR/c25.png, c55.png.
# (The old --objects mode, which patched gcb_step to run the game loop's per-frame object updates, is gone: the booted game runs its whole loop.)
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/gcb_tool.sh"
B="$GC_BUILD_DIR/crash"; mkdir -p "$B"
SHOTS="${1:?SHOTDIR}"; mkdir -p "$SHOTS"
gcb_tool_build "$B/crash_drive" "$HERE/crash_drive.c"
[ -x "$B/rhle_render" ] || GC_BUILD_DIR="$B" sh "$ROOT/tools/render/build_viewer.sh" >/dev/null
PP_STUB_QUIET=1 "$B/crash_drive" --resources "$GCT_RES" --drop 29 --nogas --steer 99999 --ticks 600 --shots "$SHOTS" 2>/dev/null
for c in c25 c55; do
  [ -f "$SHOTS/$c/frame.rdlf" ] && "$B/rhle_render" "$SHOTS/$c" "$SHOTS/$c.png" --resources "$GCT_RES" >/dev/null && echo "rendered $SHOTS/$c.png"
done
