#!/bin/bash
# tools/gate/walls_rom.sh — build + run tools/gate/walls_rom.c (docs/061 P7).
#   tools/gate/walls_rom.sh                       the port, 5 venues
#   ROM=800C5644:iii,800CF69C tools/gate/walls_rom.sh   same with ROM code for those
# Needs Rush2049-Mac/.gamecore/libgamecore_app.a (Rush2049-Mac/scripts/build_gamecore.sh).
# Build dir: $GC_BUILD_DIR (default /tmp/appfix-build6).
set -e
export PP_STUB_QUIET=1
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
APP="$ROOT/Rush2049-Mac"; . "$ROOT/tools/refactor/tree.sh"   # GC_TREE -> GC (gamecore default | game; docs/129)
B="${GC_BUILD_DIR:-$(gc_tree_default /tmp/snapfree-build9)}/gate"; mkdir -p "$B"
CF="-O1 -g -std=gnu11 -ffp-contract=off -fwrapv -fno-strict-aliasing -w -I$GC -I$GC/core -I$GC/ported/rt -I$GC/ported -I$APP/Sources/GameCoreBridge/include"
cc $CF -Dpp_unported_call=pp_rom_unported_call -Dpp_set_ipa_map=pp_rom_set_ipa_map -c "$GC/ported/rt/pp_fallback_rom.c" -o "$B/rom.o"
cc $CF -c "$GC/ported/rt/mipsi.c" -o "$B/mipsi.o"
cc $CF -o "$B/walls_rom" "$ROOT/tools/gate/walls_rom.c" "$APP/Sources/GameCoreBridge/gcb.c" "$B/rom.o" "$B/mipsi.o" "$APP/$(gc_tree_default .gamecore)/libgamecore_app.a" -lz -lm
exec "$B/walls_rom" "${RUSH_RESOURCES:-$APP/Resources}" "$@"
