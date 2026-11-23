#!/bin/sh
# game/crash/test.sh — tests of the crash10 hand ports:
#  1. test/run_crash.sh: ROM-vs-C oracle of crash detection 0x800E0B20 and the wreck timer
#     0x800D138C over the wreck-capture states (dumps/crash10/states) + designed
#     perturbations, ROM branch coverage; CRASH_MUTATION=1 adds the mutation check.
#  2. test/scan_literals_crash.py: no ROM-derived literal tables / constants in game/crash.
# Exit 0 only if every check passes (missing states: the oracle SKIPs).
GC_TREE=$(cd "$(dirname "$0")/.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -eu
case "${1:-}" in --build-only) BUILD_ONLY=1; shift;; esac; BUILD_ONLY=${BUILD_ONLY:-0}   # --build-only / BUILD_ONLY=1: compile and link every program, run none
HERE=$(cd "$(dirname "$0")" && pwd)
export BUILD_ONLY
sh "$HERE/test/run_crash.sh"
[ "$BUILD_ONLY" = 1 ] && exit 0
python3 "$HERE/test/scan_literals_crash.py"
