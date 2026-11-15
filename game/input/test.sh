#!/bin/bash
# gamecore/input validation: RDRAM replay of an emulator run with scripted buttons (docs/049).
GC_TREE=$(cd "$(dirname "$0")/.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -e
D=$(cd "$(dirname "$0")" && pwd)
B=${TMPDIR:-/tmp}/gc_input_test.$$
CC=${CC:-cc}
$CC -std=c11 -O2 -ffp-contract=off -Wall -Wextra -Wno-unused-parameter -o "$B" \
    "$D/test_input.c" "$D/input.c" "$D/../core/core.c" "$D/../core/os_shim.c" -lm
set +e
"$B" "$D/fixtures"; rc=$?
rm -f "$B"
exit $rc
