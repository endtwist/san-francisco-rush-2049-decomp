#!/bin/sh
# tools/audio/rec/run.sh SESSION FRAMES — record sched/SESSION.sched into /tmp/m64-audio2/cap/SESSION
# (build.sh first). Extra env passes through (M64DUMPS, M64SHOTS).
set -e
H=$(cd "$(dirname "$0")" && pwd)
ROM=${RUSH_ROM:-"/Users/joshuagross/Source/rush-2149-rebuild/San Francisco Rush 2049 (USA).z64"}
O=/tmp/m64-audio2/cap/$1
rm -rf "$O"; mkdir -p "$O"
# wall-clock cap (a hung game keeps the audio thread running and the VI frame limit is never
# reached: tasks.bin would grow without bound)
M64SCHED="$H/sched/$1.sched" timeout ${M64REC_TIMEOUT:-60} /tmp/m64-audio2/m64rec "$ROM" "$O" "$2" > "$O/session.log" 2>&1 || echo "m64rec: exit $? (timeout?)" >> "$O/session.log"
python3 "$H/tasks.py" "$O/tasks.bin"
