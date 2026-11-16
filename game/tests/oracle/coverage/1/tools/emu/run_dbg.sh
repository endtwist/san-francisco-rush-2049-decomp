#!/bin/sh
# coverage/1/tools/emu/run_dbg.sh SESSION MAXFRAMES TARGETS — one capture session (build_dbg.sh first):
# input coverage/1/emu_scripts/SESSION.input (poll-indexed) + SESSION.frames (frame-indexed load/btn/poke8/quit, optional); captures (8 MB RDRAM + registers at real entries of the
# TARGETS functions) -> /tmp/m64-cov1/dbg/cap/SESSION/. Refuses to start if another cov1cap runs.
GC_TREE=$(cd "$(dirname "$0")/../../../../../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -e
H=$(cd "$(dirname "$0")" && pwd); C1=$(cd "$H/../.." && pwd)
S=$1; F=$2; T=$3; case "$T" in /*) ;; *) T="$(pwd)/$T";; esac
pgrep -x cov1cap >/dev/null && { echo "cov1cap already running"; exit 1; }
ROM=${COV1_ROM:-"$(cd "$C1/../../../../.." && pwd)/San Francisco Rush 2049 (USA).z64"}
O=/tmp/m64-cov1/dbg/cap/$S; rm -rf "$O"; mkdir -p "$O"
cd /tmp/m64-cov1/dbg
COV1_INPUT_SCRIPT="$C1/emu_scripts/$S.input" COV1_FRAME_SCRIPT="$C1/emu_scripts/$S.frames" COV1_SHOT_EVERY=${COV1_SHOT_EVERY:-0} ./cov1cap "$ROM" "$T" "$O" "$F" > "$O/session.log" 2>&1
grep -E "hits [1-9]" "$O/session.log" || true
