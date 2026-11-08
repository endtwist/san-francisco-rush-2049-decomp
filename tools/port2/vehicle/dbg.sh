#!/bin/sh
# dbg.sh NAME [MAXCASES] [ORACLE-ARGS] — rt/w2_oracle.c with W2_DIFF=1 for one function of the
# final wave-2 vehicle build: every differing byte range of each failing case.
set -u
H=$(cd "$(dirname "$0")" && pwd); ROOT=$(cd "$H/../../.." && pwd); W=$ROOT/gamecore/wave2/vehicle
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/gamecore-build}; B=$GCB/wave2-vehicle/final
make -s -C "$W" BUILD="$B" oracle >/dev/null || exit 1
grep -E "^(capture|direct|capos|diros) $1 " "$W/test/cases.txt" | head -${2:-3} > "$B/dbg_cases.txt"
ROOT=$ROOT W2_DIFF=1 "$B/oracle" "$B/dbg_cases.txt" -s "$W/test/os_stubs.txt" -a "$W/test/ipa_maps.txt" -f "$1" ${3:-}
