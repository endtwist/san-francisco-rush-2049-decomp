#!/bin/bash
# tools/gate/crash_compare.sh [--nobuild] ARGS — build tools/gate/crash_compare.c against the app's
# library (Rush2049-Mac/scripts/build_gamecore.sh -> .gamecore/libgamecore_app.a, copied into the
# build dir right away so parallel lanes rebuilding the shared archive do not race this link) and
# run it (docs/078). The ROM fallback + mipsi are linked for --rom (development only).
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
APP="$ROOT/Rush2049-Mac"; . "$ROOT/tools/refactor/tree.sh"   # GC_TREE -> GC (gamecore default | game; docs/129)
export GC_BUILD_DIR="${GC_BUILD_DIR:-$(gc_tree_default /tmp/crash10-build)}"
OUT="$GC_BUILD_DIR/crash"; mkdir -p "$OUT"
if [ "$1" = "--nobuild" ]; then shift; else
  "$APP/scripts/build_gamecore.sh" >"$OUT/build_gamecore.log" 2>&1 || { tail -30 "$OUT/build_gamecore.log"; exit 1; }
  cp "$APP/$(gc_tree_default .gamecore)/libgamecore_app.a" "$OUT/libgamecore_app.a"
fi
CF="-O2 -g -std=gnu11 -ffp-contract=off -fwrapv -fno-strict-aliasing -w -I$GC -I$GC/core -I$GC/ported/rt -I$GC/ported -I$APP/Sources/GameCoreBridge/include"
cc $CF -Dpp_unported_call=pp_rom_unported_call -Dpp_set_ipa_map=pp_rom_set_ipa_map -c "$GC/ported/rt/pp_fallback_rom.c" -o "$OUT/rom.o"
cc $CF -c "$GC/ported/rt/mipsi.c" -o "$OUT/mipsi.o"
cc $CF -o "$OUT/crash_compare" "$HERE/crash_compare.c" "$APP/Sources/GameCoreBridge/gcb.c" "$OUT/rom.o" "$OUT/mipsi.o" "$OUT/libgamecore_app.a" -lz -lm -lpthread
export PP_STUB_QUIET=1
exec "$OUT/crash_compare" --resources "${RUSH_RESOURCES:-$APP/Resources}" "$@"
