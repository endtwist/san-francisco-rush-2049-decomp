#!/bin/sh
# tools/port2/loop/try.sh NAME FILE.c [oracle args...] — build a one-function
# oracle from FILE.c (a generated candidate or an override) and run it on that
# function's cases in game/tests/oracle_loop/test/cases.txt (verbose by default).
set -eu
N=$1; F=$2; shift 2
ROOT=$(cd "$(dirname "$0")/../../.." && pwd)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}
B=$(echo "$GCB/wave2-loop/try/$N" | sed 's#//*#/#g')
mkdir -p "$B/src"
cp "$F" "$B/src/$N.c"
cat > "$B/src/registry.c" <<R
#include "pp_rt.h"
extern const PPPortInfo pp_info_$N;
const PPPortInfo *const pp_registry[] = { &pp_info_$N, 0 };
const int pp_registry_count = 1;
R
make -s -C "$ROOT/game/tests/oracle_loop" oracle BUILD="$B" SRCDIR="$B/src" W2_SRCS="$N.c registry.c" >/dev/null
grep -E "^(capture|direct) $N " "$ROOT/game/tests/oracle_loop/test/cases.txt" > "$B/cases.txt" || true
ROOT="$ROOT" M64CTL=${M64CTL:-/tmp/m64ctl} "$B/oracle" "$B/cases.txt" -a "$ROOT/game/tests/oracle_loop/test/ipa_maps.txt" -s "$ROOT/game/tests/oracle_loop/test/os_stubs.txt" ${*:--v}
