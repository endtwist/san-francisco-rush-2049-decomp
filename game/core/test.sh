#!/bin/sh
# game/core/test.sh — build + run the platform-shim validation.
# Exit 0 only if every check passes. Ground-truth checks that need the ROM or
# RDRAM dumps print SKIP and are not failures when those files are missing.
GC_TREE=$(cd "$(dirname "$0")/.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
CC=${CC:-cc}
BUILD=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}/core
mkdir -p "$BUILD"
CFLAGS="-std=c11 -O1 -Wall -Wextra -Werror -ffp-contract=off"
$CC $CFLAGS -o "$BUILD/test_core" "$HERE/test_core.c" "$HERE/core.c" "$HERE/os_shim.c" "$HERE/pi_map.c"
"$BUILD/test_core"
