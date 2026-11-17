#!/bin/bash
# tools/render/online_shots.sh — render the ONLINE screens (NEW, references/front-end-screens.md) as the game draws them.
#   GC_BUILD_DIR=/tmp/<key> tools/render/online_shots.sh OUTDIR [RESOURCES]
# Runs tools/playable/run --online with each tools/playable/scripts/online/*.txt (the dump field is
# the script's "# dump N" line), dumps the mirror there, and renders the frame's display list with
# rdl_dump + rhle_render (built into $GC_BUILD_DIR/render). PNGs land in OUTDIR: development
# renders of ROM-derived frames, never committed.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
OUT="${1:?usage: online_shots.sh OUTDIR [RESOURCES]}"
RES="${2:-${RUSH_RESOURCES:-$ROOT/Rush2049-Mac/Resources}}"
GCB="${GC_BUILD_DIR:?set GC_BUILD_DIR}"
RB="$GCB/render"
mkdir -p "$OUT" "$GCB/online"
[ -x "$RB/rhle_render" ] || { make -s -C "$ROOT/game/render" BUILD="$RB" >/dev/null; GC_BUILD_DIR="$RB" sh "$HERE/build_viewer.sh" >/dev/null; }
for s in "$ROOT"/tools/playable/scripts/online/*.txt; do
  n=$(basename "$s" .txt)
  f=$(grep -oE '^# dump [0-9]+' "$s" | grep -oE '[0-9]+')
  "$ROOT/tools/playable/run" --resources "$RES" --online --script "$s" --name "$n" --fields $((f + 10)) \
      --dump-at "$f" "$GCB/online/$n.bin" > "$GCB/online/$n.log" 2>&1
  rm -rf "$GCB/online/${n}_dl"
  "$RB/rdl_dump" "$GCB/online/$n.bin" --task 0 --out "$GCB/online/${n}_dl" --pack -q >/dev/null
  "$RB/rhle_render" "$GCB/online/${n}_dl" "$OUT/$n.png" --resources "$ROOT/Rush2049-Mac/Resources" >/dev/null 2>&1
  echo "$n: $(grep -E '^\[online\] screen' "$GCB/online/$n.log" | tail -1 | sed 's/^\[online\] //') -> $OUT/$n.png"
done
