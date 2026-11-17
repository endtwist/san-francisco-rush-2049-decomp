#!/bin/bash
# tools/gate/first_frame_keys.sh — gate: the key race-start structures of the game's own start
# (the app's gcb_standalone_run, tools/gate/standalone_app.sh) equal the emulator's first race
# frame after the same menu choices made with controller input only (docs/077 sec. 3/4).
#   tools/gate/first_frame_keys.sh [--runs v00,v06,..] [--nobuild] [--emu DIR]
# For every run (default all 31: v00..v18 car 0, c01..c12 Track 1): the standalone start dumps
# its first race frame, tools/gate/key_structures.py compares the GATED structures (mode,
# venue, humans, car slots, player records, table 0x80110E78, the race-load globals, resource
# slots + directories, venue record + pointers, ghost tables) with dumps/load10/emu/NAME_grid.bin.gz
# and fails when a count differs from tools/gate/key_structures_known.txt (known, documented
# deviations; absent = 0). Emulator captures are development data (not in the public repo):
# without them the gate prints SKIP and exits 0.
# Build dir: $GC_BUILD_DIR (default /tmp/load10-build); output $GC_BUILD_DIR/keys/.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
. "$ROOT/tools/refactor/tree.sh"   # GC_TREE -> GC (default game; a scratch copy: tools/refactor/tree.sh)
export GC_BUILD_DIR="${GC_BUILD_DIR:-$(gc_tree_default /tmp/load10-build)}"
EMU="$ROOT/dumps/load10/emu"; RUNS=""; NB=""
while [ $# -gt 0 ]; do
  case "$1" in
    --runs) RUNS="$2"; shift 2;; --emu) EMU="$2"; shift 2;; --nobuild) NB=--nobuild; shift;;
    *) echo "first_frame_keys: unknown argument $1" >&2; exit 2;;
  esac
done
[ -n "$RUNS" ] || RUNS=$( (for i in $(seq 0 18); do printf "v%02d\n" $i; done; for i in $(seq 1 12); do printf "c%02d\n" $i; done) | paste -sd, -)
if [ ! -f "$EMU/v00_grid.bin.gz" ]; then echo "SKIP first_frame_keys: no emulator captures in $EMU (development data)"; exit 0; fi
OUT="$GC_BUILD_DIR/keys"; mkdir -p "$OUT"
rc=0
for r in $(echo "$RUNS" | tr ',' ' '); do
  n=${r#?}; n=$((10#$n))
  case $r in
    v*) a="--venue $n"; [ $n -ge 6 ] && [ $n -le 13 ] && a="$a --cars 0,2";;   # battle: player 2 stays on the start cursor (car 2)
    c*) a="--venue 0 --car $n";;
  esac
  # every run has a wall-clock limit (FIRST_FRAME_TIMEOUT s, default 600; the first run also builds)
  if ! perl -e '$t = shift; $p = fork; if (!$p) { setpgrp(0, 0); exec @ARGV; exit 127 }
                $SIG{ALRM} = sub { kill "KILL", -$p; exit 124 }; alarm $t; waitpid($p, 0); exit($? >> 8)' \
         "${FIRST_FRAME_TIMEOUT:-600}" "$HERE/standalone_app.sh" $NB $a --dump "$OUT/$r.bin" >"$OUT/$r.log" 2>&1; then
    echo "FAIL first_frame_keys: $r: the standalone start failed ($(grep '^SA' "$OUT/$r.log"))"; rc=1
  fi
  NB=--nobuild
done
python3 "$HERE/key_structures.py" "$OUT" "$EMU" --runs "$RUNS" --check "$HERE/key_structures_known.txt" || rc=1
exit $rc
