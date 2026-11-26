#!/bin/sh
# game/frontend validation: the fe10 oracle, ROM-vs-C over every fe10_*.c target of the SELECT TRACK / car-select hand ports
# (FE10_MUTATION=1 adds the mutation check). Exit 0 only if it passes.
GC_TREE=$(cd "$(dirname "$0")/.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -e
case "${1:-}" in --build-only) BUILD_ONLY=1; shift;; esac; BUILD_ONLY=${BUILD_ONLY:-0}; export BUILD_ONLY   # compile and link every program, run none
HERE="$(cd "$(dirname "$0")" && pwd)"
WORK="${TMPDIR:-/tmp}/game_frontend_test.$$"
mkdir -p "$WORK"
trap 'rm -rf "$WORK"' EXIT

if [ "$BUILD_ONLY" = 1 ]; then
    fe10_rc=0; sh "$HERE/test_fe10.sh" > "$WORK/fe10.log" 2>&1 || fe10_rc=$?
    [ "$fe10_rc" = 0 ] || { tail -20 "$WORK/fe10.log"; echo "FAIL: fe10 build"; exit 1; }
    echo "PASS frontend (build only)"; exit 0
fi
echo "fe10 oracle (game/frontend/test_fe10.sh)"
fe10_rc=0; sh "$HERE/test_fe10.sh" > "$WORK/fe10.log" 2>&1 || fe10_rc=$?
grep -E '^(VALIDATED|FAIL|UNTESTED|VACUOUS|COVER|PASS fe10)' "$WORK/fe10.log" || true
[ "$fe10_rc" = 0 ] || { tail -20 "$WORK/fe10.log"; echo "FAIL: fe10 oracle"; exit 1; }
echo "game/frontend: ALL VALIDATIONS PASSED"
