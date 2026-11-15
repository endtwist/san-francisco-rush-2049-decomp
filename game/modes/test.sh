#!/bin/bash
# gamecore/modes validation (docs/048): stunt scoring + controller-pak layer.
# Every fixture is ground truth from the ROM: differential cases produced by
# running the ROM machine code (tools/modes/mipsemu.py) over live RDRAM, a live
# emulator breakpoint capture, and an emulator-written controller-pak image.
GC_TREE=$(cd "$(dirname "$0")/.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -e
D=$(cd "$(dirname "$0")" && pwd)
B=${TMPDIR:-/tmp}/gc_modes_test.$$
CC=${CC:-cc}
$CC -std=c11 -O2 -ffp-contract=off -Wall -Wextra -Wno-unused-parameter -o "$B" \
    "$D/test_modes.c" "$D/stunt.c" "$D/pak.c" "$D/ghost.c" "$D/../core/core.c" "$D/../core/os_shim.c" -lm
set +e
"$B" "$D/fixtures"; rc=$?
rm -f "$B"
exit $rc
