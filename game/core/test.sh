#!/bin/sh
# game/core/test.sh — build + run the platform-shim validation.
# Exit 0 only if every check passes. Ground-truth checks that need the ROM or
# RDRAM dumps print SKIP and are not failures when those files are missing.
GC_TREE=$(cd "$(dirname "$0")/.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -eu
case "${1:-}" in --build-only) BUILD_ONLY=1; shift;; esac; BUILD_ONLY=${BUILD_ONLY:-0}   # --build-only / BUILD_ONLY=1: compile and link every program, run none
HERE=$(cd "$(dirname "$0")" && pwd)
CC=${CC:-cc}
BUILD=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}/core
mkdir -p "$BUILD"
CFLAGS="-std=c11 -O1 -Wall -Wextra -Werror -ffp-contract=off"
$CC $CFLAGS -o "$BUILD/test_core" "$HERE/test_core.c" "$HERE/core.c" "$HERE/test/rdram_mirror.c" "$HERE/os_shim.c" "$HERE/pi_map.c"
if [ "$BUILD_ONLY" = 1 ]; then echo "PASS core (build only)"; else "$BUILD/test_core"; fi
