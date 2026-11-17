#!/bin/sh
# try.sh NAME [CFILE] [oracle args...] — build a one-function oracle for NAME from
# CFILE (default: game/tests/oracle_world/overrides/NAME.c, else gen/NAME.c) and run
# every case of NAME in game/tests/oracle_world/test/cases.txt with -v (failures only).
set -eu
H=$(cd "$(dirname "$0")" && pwd); ROOT=$(cd "$H/../../.." && pwd)
W=$ROOT/game/tests/oracle_world
N=$1; shift
C=""
if [ $# -gt 0 ]; then case "$1" in *.c) C=$1; shift ;; esac; fi
[ -n "$C" ] || { [ -f "$W/overrides/$N.c" ] && C=$W/overrides/$N.c || C=$W/gen/$N.c; }
EXE=$(cd "$H" && python3 -B -c "
import gen
a={x:y for x,y,_ in gen.batch()}['$N']
print(gen.build_oracle('try_$N',[('$N',a,'$C')]))" | tail -1)
ROOT=$ROOT M64CTL=${M64CTL:-/tmp/m64ctl} "$EXE" "$W/test/cases.txt" -f "$N" -a "$W/test/ipa_maps.txt" -v "$@" | grep -v '^  PASS' | grep -v '^CASE.*PASS' | tail -${TRY_LINES:-40}
