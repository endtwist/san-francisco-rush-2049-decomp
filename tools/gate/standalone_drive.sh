#!/bin/bash
# tools/gate/standalone_drive.sh [--nobuild] ARGS — build tools/gate/standalone_drive.c against
# Rush2049-Mac/.gamecore/libgamecore_app.a + GameCoreBridge/gcb.c and run it (docs/075 sec. 5).
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
APP="$ROOT/Rush2049-Mac"; . "$ROOT/tools/refactor/tree.sh"   # GC_TREE -> GC (default game; a scratch copy: tools/refactor/tree.sh)
export GC_BUILD_DIR="${GC_BUILD_DIR:-$(gc_tree_default /tmp/snapfree-build9)}"
OUT="$GC_BUILD_DIR/standalone"; mkdir -p "$OUT"
if [ "$1" = "--nobuild" ]; then shift; else "$APP/scripts/build_gamecore.sh" >"$OUT/build_gamecore.log" 2>&1 || { tail -30 "$OUT/build_gamecore.log"; exit 1; }; fi
BIN="$OUT/standalone_drive"
cc -O2 -g -std=gnu11 -ffp-contract=off -fwrapv -fno-strict-aliasing -w -I "$APP/Sources/GameCoreBridge/include" -I "$GC" -I "$GC/core" -I "$GC_RT" \
   -o "$BIN" "$HERE/standalone_drive.c" "$APP/Sources/GameCoreBridge/gcb.c" -L "$APP/$(gc_tree_default .gamecore)" -lgamecore_app -lz -lm -lpthread
export PP_STUB_QUIET=${PP_STUB_QUIET:-1}
exec "$BIN" --resources "${RUSH_RESOURCES:-$APP/Resources}" "$@"
