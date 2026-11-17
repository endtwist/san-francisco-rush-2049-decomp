#!/bin/bash
# tools/audio/app/sweep.sh [TICKS] — every app start image (Rush2049-Mac/Resources/start), the app's
# race path headless (appaudio), twice: as the app runs today (gcb's four sound STUBs) and with
# the change proposed in references/audio-musyx.md (APPAUDIO_NEW=1 + GCB_SOUND_STUBS_OFF=1: the
# production sound ports, the sound-command thread attached). Table: faults / commands / peak.
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
B="${GC_BUILD_DIR:-/tmp/audio-build6}"
A="$B/appaudio/appaudio"
R="${RUSH_RESOURCES:-$B/resources}"
T=${1:-900}
printf '%-22s %-28s %-40s\n' snapshot "today (STUBs): faults" "proposed: faults cmds peak clipped"
for s in "$ROOT"/Rush2049-Mac/Resources/start/snap_*.gz; do
  n=$(basename "$s"); [ "$n" = snap_menu_music.gz ] && continue
  o=$("$A" "$R" "$s" "$T" 2>/dev/null | grep '^APPAUDIO')
  b=$(GCB_SOUND_STUBS_OFF=1 "$A" "$R" "$s" "$T" 2>/dev/null | grep '^APPAUDIO')
  p=$(APPAUDIO_NEW=1 GCB_SOUND_STUBS_OFF=1 "$A" "$R" "$s" "$T" 2>/dev/null | grep '^APPAUDIO')
  f() { echo "$1" | grep -oE " $2=[^ ]+" | cut -d= -f2; }
  printf '%-22s %-6s (ports, no thread: %-5s) %-6s %-6s %-6s %s\n' "$n" "$(f "$o" faults)" "$(f "$b" faults)" "$(f "$p" faults)" "$(f "$p" sound_cmds)" "$(f "$p" peak)" "$(f "$p" clipped)"
done
