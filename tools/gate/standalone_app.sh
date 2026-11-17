#!/bin/bash
# tools/gate/standalone_app.sh — build Rush2049-Mac/.gamecore/libgamecore_app.a (scripts/build_gamecore.sh,
# $GC_BUILD_DIR) and tools/gate/standalone_app.c against it + GameCoreBridge/gcb.c, then run it (docs/075).
#   tools/gate/standalone_app.sh [--nobuild] ARGS...      (ARGS: see standalone_app.c; --resources defaults
#                                                           to $RUSH_RESOURCES, else Rush2049-Mac/Resources)
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
APP="$ROOT/Rush2049-Mac"; . "$ROOT/tools/refactor/tree.sh"   # GC_TREE -> GC (default game; a scratch copy: tools/refactor/tree.sh)
export GC_BUILD_DIR="${GC_BUILD_DIR:-$(gc_tree_default /tmp/snapfree-build6)}"
OUT="$GC_BUILD_DIR/standalone"; mkdir -p "$OUT"
if [ "$1" = "--nobuild" ]; then shift; else "$APP/scripts/build_gamecore.sh" >"$OUT/build_gamecore.log" 2>&1 || { tail -30 "$OUT/build_gamecore.log"; exit 1; }; fi
BIN="$OUT/standalone_app"
NEED=0; [ -x "$BIN" ] || NEED=1
for s in "$HERE/standalone_app.c" "$APP/Sources/GameCoreBridge/gcb.c" "$APP/Sources/GameCoreBridge/include/gcb.h" "$APP/$(gc_tree_default .gamecore)/libgamecore_app.a"; do [ "$s" -nt "$BIN" ] && NEED=1; done
if [ $NEED = 1 ]; then
  cc -O2 -g -std=gnu11 -ffp-contract=off -fwrapv -fno-strict-aliasing -w -I "$APP/Sources/GameCoreBridge/include" -I "$GC" -I "$GC/core" -I "$GC_RT" \
     -o "$BIN" "$HERE/standalone_app.c" "$APP/Sources/GameCoreBridge/gcb.c" -L "$APP/$(gc_tree_default .gamecore)" -lgamecore_app -lz -lm -lpthread
fi
RES="${RUSH_RESOURCES:-$APP/Resources}"
export PP_STUB_QUIET=1
exec "$BIN" --resources "$RES" "$@"
