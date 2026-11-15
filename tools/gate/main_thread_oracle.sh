#!/bin/bash
# tools/gate/main_thread_oracle.sh [gcb.c] — build + run tools/gate/main_thread_oracle.c
# (docs/061 P7) on the race / battle / stunt / obstacle start images (test fixtures under
# dumps/standalone/fixtures/start, docs/075 sec. 7; SNAPFIX=DIR overrides).
# Optional first argument: a gcb.c to test instead of the app's (mutation runs).
# Needs Rush2049-Mac/.gamecore/libgamecore_app.a. Build dir: $GC_BUILD_DIR (default /tmp/appfix-build6).
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
APP="$ROOT/Rush2049-Mac"; . "$ROOT/tools/refactor/tree.sh"   # GC_TREE -> GC (gamecore default | game; docs/129)
B="${GC_BUILD_DIR:-$(gc_tree_default /tmp/snapfree-build9)}/gate"; mkdir -p "$B"
GCBC="${1:-$APP/Sources/GameCoreBridge/gcb.c}"
CF="-O1 -g -std=gnu11 -ffp-contract=off -fwrapv -fno-strict-aliasing -w -I$GC -I$GC/core -I$GC/ported/rt -I$GC/ported -I$GC/ported/shims -I$APP/Sources/GameCoreBridge/include"
[ "$B/rom.o" -nt "$GC/ported/rt/pp_fallback_rom.c" ] || cc $CF -Dpp_unported_call=pp_rom_unported_call -Dpp_set_ipa_map=pp_rom_set_ipa_map -c "$GC/ported/rt/pp_fallback_rom.c" -o "$B/rom.o"
[ "$B/mipsi.o" -nt "$GC/ported/rt/mipsi.c" ] || cc $CF -c "$GC/ported/rt/mipsi.c" -o "$B/mipsi.o"
BIN="$B/main_thread_oracle${MT_TAG:+_$MT_TAG}"
cc $CF -o "$BIN" "$ROOT/tools/gate/main_thread_oracle.c" "$GCBC" "$B/rom.o" "$B/mipsi.o" "$APP/$(gc_tree_default .gamecore)/libgamecore_app.a" -lz -lm
S="${SNAPFIX:-$ROOT/dumps/standalone/fixtures/start}"   # dev fixtures (docs/075 sec. 7): the app has no start snapshots
exec "$BIN" "$S/snap_track2.gz" "$S/snap_battle1.gz" "$S/snap_stunt1.gz" "$S/snap_obstacle1.gz"
