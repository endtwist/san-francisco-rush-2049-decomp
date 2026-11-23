#!/bin/bash
# tools/gate/gcb_tool.sh — shared build step of the tools that drive the app's bridge (Rush2049-Mac GameCoreBridge/gcb.c) headless.
#   . tools/gate/gcb_tool.sh; gcb_tool_build OUT SRC.c [more cc args]     builds OUT linked with gcb.c and the app's library
# The app's merge script (scripts/build_gamecore.sh) runs with its output directory redirected into $GC_BUILD_DIR/appout: nothing in the
# app tree is written. The tools use the current bridge only: gcb_init, gcb_resources_init, gcb_boot_quickstart, gcb_boot_start,
# gcb_boot_tick, gcb_boot_info and the typed accessors of gcb.h; a start is the game's own menus driven by pad presses (one boot per process).
# Sets: ROOT GC APP GC_BUILD_DIR GCT_RES (the resources folder: $RUSH_RESOURCES, else Rush2049-Mac/Resources).
# GCT_NOLIB=1: skip the library merge (already built in this GC_BUILD_DIR).
GCT_HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$GCT_HERE/../.." && pwd)"
APP="$ROOT/Rush2049-Mac"
. "$ROOT/tools/refactor/tree.sh"   # GC_TREE -> GC (default game; a scratch copy: tools/refactor/tree.sh)
export GC_BUILD_DIR="${GC_BUILD_DIR:-$(gc_tree_default /tmp/gcb-tools-build)}"
GCT_RES="${RUSH_RESOURCES:-$APP/Resources}"
gcb_tool_build() {
  local out="$1"; shift
  local o="$GC_BUILD_DIR/gcbtool"; mkdir -p "$o"
  if [ -z "${GCT_NOLIB:-}" ]; then
    sed -e "s#^APP=.*#APP=\"$APP\"#" -e "s#^OUT=.*#OUT=\"$GC_BUILD_DIR/appout\"#" "$APP/scripts/build_gamecore.sh" > "$o/build_gamecore.sh"
    bash "$o/build_gamecore.sh" >"$o/build_gamecore.log" 2>&1 || { tail -30 "$o/build_gamecore.log" >&2; return 1; }
  fi
  cc -O2 -g -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w -I"$APP/Sources/GameCoreBridge/include" -I"$GC" -I"$GC/core" -I"$GC/runtime" \
     -o "$out" "$@" "$APP/Sources/GameCoreBridge/gcb.c" "$GC_BUILD_DIR/appout/libgamecore_app.a" -lz -lm -lpthread
}
