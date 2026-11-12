#!/bin/bash
# DEV-ONLY: build + run tools/xtrack/proto_drive.c (RUSH_XTRACK prototype headless check). Same build as drive_cmp.sh.
set -e
export PP_STUB_QUIET=1
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
GC="$ROOT/gamecore"; APP="$ROOT/Rush2049-Mac"
B="${GC_BUILD_DIR:-/tmp/xtrack-build}/proto"; mkdir -p "$B"
[ -f "$B/libgamecore_app.a" ] || cp "$APP/.gamecore/libgamecore_app.a" "$B/libgamecore_app.a"
CF="-O1 -g -std=gnu11 -ffp-contract=off -fwrapv -fno-strict-aliasing -w -I$GC -I$GC/core -I$GC/ported/rt -I$GC/ported -I$APP/Sources/GameCoreBridge/include"
[ -f "$B/rom.o" ] || cc $CF -Dpp_unported_call=pp_rom_unported_call -Dpp_set_ipa_map=pp_rom_set_ipa_map -c "$GC/ported/rt/pp_fallback_rom.c" -o "$B/rom.o"
[ -f "$B/mipsi.o" ] || cc $CF -c "$GC/ported/rt/mipsi.c" -o "$B/mipsi.o"
cc $CF -o "$B/proto_drive" "$ROOT/tools/xtrack/proto_drive.c" "$APP/Sources/GameCoreBridge/gcb.c" "$B/rom.o" "$B/mipsi.o" "$B/libgamecore_app.a" -lz -lm
exec "$B/proto_drive" "${RUSH_RESOURCES:-$APP/Resources}" "$@"
