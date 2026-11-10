#!/bin/bash
# tools/port/bootcap.sh — build tools/port/bootcap.c with tools/playable/run's source list and
# run it: captures of the booted game + the ports it reaches (docs/059 sec. 14).
#   tools/port/bootcap.sh SCRIPT_NAME FIELDS AT_LIST OUTDIR      (SCRIPT_NAME of tools/playable/scripts)
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"; ROOT="$(cd "$HERE/../.." && pwd)"; GC="$ROOT/gamecore"
GCB="${GC_BUILD_DIR:-/tmp/gamecore-build}"; OUT="$GCB/bootcap"; mkdir -p "$OUT"
make -s -C "$GC/ported" lib GC_BUILD_DIR="$GCB" >/dev/null
# the playable runner's sources (boot spine + run.c), run.c replaced by bootcap.c
SRCS=$(sed -n 's/^SRCS="\(.*\)"$/\1/p' "$ROOT/tools/playable/run" | sed "s#\$GC#$GC#g; s#\$HERE/run.c#$HERE/bootcap.c#")
EXTRA=$(sed -e ':a' -e '/\\$/N; s/\\\n//; ta' "$ROOT/tools/playable/run" | grep -o '"\$GC/core/core.c".*-lpthread' | head -1 | sed "s#\$GC#$GC#g; s#\$GCB#$GCB#g; s#\"##g")
CF="-O2 -g -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -Wall -Wno-unused-function -I$GC/ported/rt -I$GC/ported -I$GC/core -I$GC/boot -I$GC"
cc $CF -o "$OUT/bootcap" $SRCS "$GCB/ported/libgamecore_ported.a" $EXTRA
RES="${RUSH_RESOURCES:-$GCB/resources}"
grep -q 'consumed$' "$RES/data/MANIFEST.txt" 2>/dev/null || python3 "$ROOT/tools/playable/make_resources.py" "$RES" >&2
[ $# -ge 4 ] || exit 0
mkdir -p "$4"
PP_STUB_QUIET=1 "$OUT/bootcap" --resources "$RES" --script "$ROOT/tools/playable/scripts/$1.txt" --name "$1" \
  --fields "$2" --at "$3" --out "$4" --reach "$4/$1.reach.txt"
