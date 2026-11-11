#!/bin/bash
# tools/gate/first_frame_report.sh OURS_DIR [OUT_DIR] — development report (docs/077 sec. 4):
# for every run with a first-race-frame dump OURS_DIR/NAME.bin (tools/gate/first_frame_keys.sh
# leaves them in $GC_BUILD_DIR/keys) and an emulator capture dumps/load10/emu/NAME_grid.bin.gz:
#   OUT_DIR/NAME.txt        tools/gate/venue_diff.py --list ALL (every range with its class)
#   OUT_DIR/SUMMARY.txt     the per-class totals of every run + the open (UNEXPLAINED + WINDOW?) bytes
#   OUT_DIR/OPEN.txt        every open range of every run
#   OUT_DIR/KEY_STRUCTURES.txt  tools/gate/key_structures.py
# OUT_DIR default dumps/load10/diff.
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
OURS="$1"; OUT="${2:-$ROOT/dumps/load10/diff}"; EMU="$ROOT/dumps/load10/emu"
mkdir -p "$OUT"; : >"$OUT/SUMMARY.txt"; : >"$OUT/OPEN.txt"
for f in "$OURS"/[vc][0-9][0-9].bin; do
  r=$(basename "$f" .bin); [ -f "$EMU/${r}_grid.bin.gz" ] || continue
  n=${r#?}; n=$((10#$n)); v=$n; case $r in c*) v=0;; esac
  python3 "$HERE/venue_diff.py" "$EMU/${r}_grid.bin.gz" "$f" --venue $v --list ALL --max 100000 >"$OUT/$r.txt"
  { echo "== $r $(head -1 "$OUT/$r.txt")"; awk 'NR>1 && !/^[0-9A-F]{8}-/' "$OUT/$r.txt"; } >>"$OUT/SUMMARY.txt"
  grep -E ' (UNEXPLAINED|WINDOW\?:)' "$OUT/$r.txt" | sed "s/^/$r /" >>"$OUT/OPEN.txt" || true
done
python3 "$HERE/key_structures.py" "$OURS" "$EMU" --write "$OUT/KEY_STRUCTURES.txt" >/dev/null
echo "report: $OUT (SUMMARY.txt, OPEN.txt, KEY_STRUCTURES.txt, NAME.txt)"
