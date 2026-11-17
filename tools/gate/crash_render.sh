#!/bin/bash
# tools/gate/crash_render.sh [--objects] SHOTDIR — DEVELOPMENT / verification: the
# 'drop' wreck in the app's library (tools/gate/crash_drive.c, standalone start, HLE live on),
# the live frames 25 / 55 ticks after the crash rendered offscreen by tools/render/rhle_render
# (the app's RenderHLE) to SHOTDIR/c25.png, c55.png, and the effect-record handles printed.
# --objects: link a private copy of GameCoreBridge/gcb.c in which gcb_step also runs the game
# loop's per-frame object updates after the race frame update (UpdateActiveObjects 0x800F733C,
# PhysicsObjectList_Update 0x800B0868; ROM order: game/boot/boot_spine.c) — the gap
# references/race-rules.md found (the explosion's callback objects are never run); the shipped gcb.c is
# not modified by this script.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"; ROOT="$(cd "$HERE/../.." && pwd)"
APP="$ROOT/Rush2049-Mac"; . "$ROOT/tools/refactor/tree.sh"   # GC_TREE -> GC (default game; a scratch copy: tools/refactor/tree.sh)
B="${GC_BUILD_DIR:-$(gc_tree_default /tmp/crash10-build)}/crash"; mkdir -p "$B"
OBJ=0; [ "${1:-}" = "--objects" ] && { OBJ=1; shift; }
SHOTS="${1:?SHOTDIR}"; mkdir -p "$SHOTS"
SRC="$APP/Sources/GameCoreBridge/gcb.c"
if [ $OBJ = 1 ]; then
  python3 - "$SRC" "$B/gcb_objects.c" <<'PY'
import sys
s = open(sys.argv[1]).read()
k = '            guarded_call0(0x800FA9B4u, "race_frame_update", race_frame_update);\n'
assert s.count(k) == 1, 'gcb.c changed: race_frame_update call site not found once'
s = s.replace(k, k + '            pp_call_v(0x800F733Cu, "", "UpdateActiveObjects", 0);        /* references/race-rules.md: game loop order */\n'
                     '            pp_call_v(0x800B0868u, "", "PhysicsObjectList_Update", 0);\n')
open(sys.argv[2], 'w').write(s)
PY
  SRC="$B/gcb_objects.c"
fi
[ -f "$B/libgamecore_app.a" ] || { echo "no $B/libgamecore_app.a (run tools/gate/crash_compare.sh once)"; exit 1; }
cc -O2 -g -std=gnu11 -ffp-contract=off -fwrapv -fno-strict-aliasing -w -I "$APP/Sources/GameCoreBridge/include" -I "$GC" -I "$GC/core" -I "$GC_RT" \
   -o "$B/crash_drive_$OBJ" "$HERE/crash_drive.c" "$SRC" "$B/libgamecore_app.a" -lz -lm -lpthread
[ -x "$B/rhle_render" ] || GC_BUILD_DIR="$B" sh "$ROOT/tools/render/build_viewer.sh" >/dev/null
PP_STUB_QUIET=1 "$B/crash_drive_$OBJ" --resources "${RUSH_RESOURCES:-$APP/Resources}" --drop 29 --nogas --steer 99999 --ticks 600 --shots "$SHOTS" 2>/dev/null
for c in c25 c55; do
  [ -f "$SHOTS/$c/frame.rdlf" ] && "$B/rhle_render" "$SHOTS/$c" "$SHOTS/$c.png" --resources "${RUSH_RESOURCES:-$APP/Resources}" >/dev/null && echo "rendered $SHOTS/$c.png"
done
