#!/bin/bash
# tools/gate/playable_keys.sh [RUNS] — the menus-to-race key-structure gate (docs/076 sec. 7).
#
# For each run (default c02,v00,v14) tools/playable boots from power-on and drives the menus with the
# controller script tools/playable/keyscripts/RUN.txt (the same choices as the emulator capture
# dumps/load10/emu/RUN.prog: c02 SINGLE RACE venue 0 car 2, v00 the same with car 0, v14 STUNT venue 14
# car 0), dumps the mirror at the first retrace in the first race frame (state 0x200000) and compares
# the gated key structures (tools/gate/key_structures.py) with the emulator's first race frame
# (dumps/load10/emu/RUN_grid.bin.gz). FAIL on any difference not listed in
# tools/gate/playable_keys_known.txt, and on a run that does not reach 0x200000 (TIMEOUT / DIED / missing).
#   GC_BUILD_DIR=/tmp/<key> tools/gate/playable_keys.sh [c02,v00,v14]
# Every run has a wall-clock limit (PLAYABLE_TIMEOUT, default 600 s). Logs: $GC_BUILD_DIR/gate/playable_keys/.
set -u
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
. "$ROOT/tools/refactor/tree.sh"   # GC_TREE -> GC (default game; a scratch copy: tools/refactor/tree.sh)
: "${GC_BUILD_DIR:?set GC_BUILD_DIR}"
RUNS="${1:-c02,v00,v14}"
OUT="$GC_BUILD_DIR/gate/playable_keys"; rm -rf "$OUT"; mkdir -p "$OUT"
EMU="$ROOT/dumps/load10/emu"
for r in ${RUNS//,/ }; do
  S="$ROOT/tools/playable/keyscripts/$r.txt"
  F=$(grep -oE '^#\s*fields\s+[0-9]+' "$S" | grep -oE '[0-9]+')
  "$ROOT/tools/playable/run" --resources "$ROOT/Rush2049-Mac/Resources" --script "$S" --name "$r" --fields "${F:-1200}" \
     --timeout "${PLAYABLE_TIMEOUT:-600}" --dump-first 200000 "$OUT/$r.bin" > "$OUT/$r.log" 2>"$OUT/$r.err"
  echo "$r: $(grep -E '^(DUMP|SUMMARY|TIMEOUT|DIED)' "$OUT/$r.log" | head -1 | cut -c1-120)"
done
python3 "$ROOT/tools/gate/key_structures.py" "$OUT" "$EMU" --runs "$RUNS" --check "$ROOT/tools/gate/playable_keys_known.txt" --write "$OUT/KEY_STRUCTURES.txt"
