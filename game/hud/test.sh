#!/bin/bash
# gamecore/hud validation: minimap texture vs RDRAM + text-call traces (docs/049).
GC_TREE=$(cd "$(dirname "$0")/.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -e
D=$(cd "$(dirname "$0")" && pwd)
B=${TMPDIR:-/tmp}/gc_hud_test.$$
CC=${CC:-cc}
$CC -std=c11 -O2 -ffp-contract=off -Wall -Wextra -Wno-unused-parameter -o "$B" \
    "$D/test_hud.c" "$D/hud.c" "$D/../core/core.c" "$D/../core/os_shim.c" -lm
set +e
"$B" "$D/fixtures"; rc=$?
rm -f "$B"
exit $rc
