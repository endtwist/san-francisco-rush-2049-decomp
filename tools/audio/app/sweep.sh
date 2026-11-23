#!/bin/bash
# tools/audio/app/sweep.sh [TICKS] [VENUE...] — every venue's race start (default: TRACK 1, TRACK 2, BATTLE 1, STUNT 1, OBSTACLE 1), the app's race
# path headless (appaudio), one process per venue (the boot is exclusive per process). Table: faults / audio tasks / frames / peak / clipped.
HERE="$(cd "$(dirname "$0")" && pwd)"
B="${GC_BUILD_DIR:-/tmp/audio-build6}"
A="$B/appaudio/appaudio"
R="${RUSH_RESOURCES:-$B/resources}"
T=${1:-900}; shift 2>/dev/null
V=${*:-"0 1 6 14 18"}
printf '%-6s %-8s %-12s %-10s %-8s %-8s\n' venue faults audio_tasks frames peak clipped
for v in $V; do
  o=$("$A" "$R" "$v" "$T" 2>/dev/null | grep '^APPAUDIO')
  f() { echo "$o" | grep -oE " $1=[^ ]+" | cut -d= -f2; }
  printf '%-6s %-8s %-12s %-10s %-8s %-8s\n' "$v" "$(f faults)" "$(f audio_tasks)" "$(f frames)" "$(f peak)" "$(f clipped)"
done
