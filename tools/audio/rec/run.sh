#!/bin/sh
# tools/audio/rec/run.sh SESSION FRAMES — record sched/SESSION.sched into /tmp/m64-audio2/cap/SESSION
# (build.sh first). Extra env passes through (M64DUMPS, M64SHOTS).
set -e
H=$(cd "$(dirname "$0")" && pwd)
ROM=${RUSH_ROM:-"/Users/joshuagross/Source/rush-2149-rebuild/San Francisco Rush 2049 (USA).z64"}
O=/tmp/m64-audio2/cap/$1
rm -rf "$O"; mkdir -p "$O"
M64SCHED="$H/sched/$1.sched" /tmp/m64-audio2/m64rec "$ROM" "$O" "$2" > "$O/session.log" 2>&1
python3 "$H/tasks.py" "$O/tasks.bin"
