#!/bin/bash
# gamecore/battle/test.sh — build + run the battle/ovl2 differential validation.
# Exits 0 only if every case passes (cases whose fixture is missing SKIP).
GC_TREE=$(cd "$(dirname "$0")/.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
OUT="${TMPDIR:-/tmp}/game_battle_test.$$"
mkdir -p "$OUT"
CC="${CC:-cc}"
# -ffp-contract=off: MIPS has no FMA; contraction would change binary32 results.
CFLAGS="-std=c11 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -ffp-contract=off -fno-strict-aliasing"
$CC $CFLAGS -o "$OUT/battle_harness" \
    "$HERE"/src/battle_*.c "$HERE/src/bx_mem.c" \
    "$HERE/test/mipsi.c" "$HERE/test/bx_ext_oracle.c" "$HERE/test/harness.c" "$HERE/test/cases.c" "$HERE/test/cases2.c" "$HERE/test/cases3.c" "$HERE/test/cases4.c" \
    -lz -lm
# The production build (no oracle, no battle-local stub) is
# gamecore/ported/hand/battle_adapters.c + battle/prod/bx_ext_pp.c, checked by
# test/prod.sh (external resolution + smoke run on real dumps; docs/068 sec. 4).
set +e
if [ "$1" = "--scan" ]; then "$OUT/battle_harness" "$@"; elif [ "$1" = "--trace" ]; then "$OUT/battle_harness" "$@" -d "$HERE/../../dumps"; else "$OUT/battle_harness" -f "$HERE/fixtures" -d "$HERE/../../dumps" "$@"; fi
rc=$?
# emulator-vs-oracle per-frame trace around a battle hit (docs/068 sec. 5)
if [ -z "$1" ] && [ -f "$HERE/../../dumps/battle/hit_k0/h_000.bin.gz" ]; then
    "$OUT/battle_harness" --trace battle/hit_k0/h 0 14 -d "$HERE/../../dumps" | grep -E "^TRACE|MISMATCH|FAIL" || true
    "$OUT/battle_harness" --trace battle/hit_k0/h 0 14 -d "$HERE/../../dumps" >/dev/null || rc=1
fi
rm -rf "$OUT"
exit $rc
