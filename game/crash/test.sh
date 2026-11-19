#!/bin/sh
# game/crash/test.sh — tests of the crash10 hand ports:
#  1. test/run_crash.sh: ROM-vs-C oracle of crash detection 0x800E0B20 and the wreck timer
#     0x800D138C over the wreck-capture states (dumps/crash10/states) + designed
#     perturbations, ROM branch coverage; CRASH_MUTATION=1 adds the mutation check.
#  2. test/scan_literals_crash.py: no ROM-derived literal tables / constants in game/crash.
# Exit 0 only if every check passes (missing states: the oracle SKIPs).
GC_TREE=$(cd "$(dirname "$0")/.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
. "$GC_TREE/native_branch.sh"
if native_mixed; then
  native_defer "crash oracle (run_crash.sh) links crash_wreck.c, whose crash_wreck_timer is converted and reads the native state"
else
  sh "$HERE/test/run_crash.sh"
fi
python3 "$HERE/test/scan_literals_crash.py"
