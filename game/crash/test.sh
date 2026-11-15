#!/bin/sh
# gamecore/crash/test.sh — tests of the crash10 hand ports (docs/078):
#  1. test/run_crash.sh: ROM-vs-C oracle of crash detection 0x800E0B20 and the wreck timer
#     0x800D138C over the wreck-capture states (dumps/crash10/states) + designed
#     perturbations, ROM branch coverage; CRASH_MUTATION=1 adds the mutation check.
#  2. test/scan_literals_crash.py: no ROM-derived literal tables / constants in gamecore/crash.
# Exit 0 only if every check passes (missing states: the oracle SKIPs).
GC_TREE=$(cd "$(dirname "$0")/.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
sh "$HERE/test/run_crash.sh"
python3 "$HERE/test/scan_literals_crash.py"
