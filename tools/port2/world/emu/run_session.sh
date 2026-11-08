#!/bin/sh
# tools/port2/world/emu/run_session.sh SESSION MAXFRAMES [TARGETS] — run the capture emulator
# (build.sh first) with sessions/SESSION.input; captures go to /tmp/m64-w2-world/cap/SESSION/
# (8 MB RDRAM + registers at real function entries). Default TARGETS: sessions/all.targets.
set -e
H=$(cd "$(dirname "$0")" && pwd)
S=$1; F=$2; T=${3:-$H/sessions/all.targets}; case "$T" in /*) ;; *) T="$(pwd)/$T";; esac
ROM=${W2_ROM:-"/Users/joshuagross/Source/rush-2149/San Francisco Rush 2049 (USA).z64"}
O=/tmp/m64-w2-world/cap/$S
rm -rf "$O"; mkdir -p "$O"
cd /tmp/m64-w2-world
W2_INPUT_SCRIPT="$H/sessions/${W2_INPUT:-$S}.input" W2_SHOT_EVERY=${W2_SHOT_EVERY:-0} ./w2cap "$ROM" "$T" "$O" "$F" > "$O/session.log" 2>&1
grep -E "hits [1-9]" "$O/session.log" || true
