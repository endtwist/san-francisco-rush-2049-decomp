#!/bin/bash
# tools/xtrack/drive_cmp.sh — build + run tools/xtrack/drive_cmp.c (docs/093-n64-road-format.md sec. 5).
#   tools/xtrack/drive_cmp.sh VENUE TICKS STEER variant...      (variant: real | path/to/road.bin)
# Needs Rush2049-Mac/.gamecore/libgamecore_app.a (Rush2049-Mac/scripts/build_gamecore.sh);
# it is copied to $GC_BUILD_DIR first so a concurrent rebuild cannot change it mid-run.
set -e
export PP_STUB_QUIET=1
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
GC="$ROOT/gamecore"; APP="$ROOT/Rush2049-Mac"
B="${GC_BUILD_DIR:-/tmp/xtrack-build}/drive"; mkdir -p "$B"
[ -f "$B/libgamecore_app.a" ] || cp "$APP/.gamecore/libgamecore_app.a" "$B/libgamecore_app.a"
CF="-O1 -g -std=gnu11 -ffp-contract=off -fwrapv -fno-strict-aliasing -w -I$GC -I$GC/core -I$GC/ported/rt -I$GC/ported -I$APP/Sources/GameCoreBridge/include"
if [ ! -x "$B/drive_cmp" ] || [ "$ROOT/tools/xtrack/drive_cmp.c" -nt "$B/drive_cmp" ]; then
  cc $CF -Dpp_unported_call=pp_rom_unported_call -Dpp_set_ipa_map=pp_rom_set_ipa_map -c "$GC/ported/rt/pp_fallback_rom.c" -o "$B/rom.o"
  cc $CF -c "$GC/ported/rt/mipsi.c" -o "$B/mipsi.o"
  cc $CF -o "$B/drive_cmp" "$ROOT/tools/xtrack/drive_cmp.c" "$APP/Sources/GameCoreBridge/gcb.c" "$B/rom.o" "$B/mipsi.o" "$B/libgamecore_app.a" -lz -lm
fi
exec "$B/drive_cmp" "${RUSH_RESOURCES:-$APP/Resources}" "$@"
