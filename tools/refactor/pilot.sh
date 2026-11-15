#!/bin/sh
# tools/refactor/pilot.sh -- phase-1 pilot of the rewriter (docs/131 sec. 6).
#   tools/refactor/pilot.sh [SCRATCH]     (default: $TMPDIR/refactor-pilot)
# Copies gamecore/ twice into SCRATCH (orig/, new/; gamecore/ itself is never
# touched), runs passes stmtexpr,casts,parens,hexfloat on the pilot files in
# new/ with the object gate, checks every pilot file with objcmp.py, and writes
# the evidence to tools/refactor/pilot/: report.tsv, gate.tsv, objcmp.tsv,
# manifest.json (paths made relative), stats.tsv and one .diff per file.
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
S="${1:-${TMPDIR:-/tmp}/refactor-pilot}"
EV="$HERE/pilot"
FILES="
wave2/ui/overrides/func_800E7038.c
ported/gen/render/func_8008A46C.c
ported/gen/physics/physics_friction_apply.c
ported/gen/camera/viewport_scale.c
wave2/musyx/gen/audio_bus_mix.c
race/drone_catchup.c
ported/gen/game_loop/championship_standings.c
"
[ -x "$HERE/build/rush-rewrite" ] || "$HERE/build.sh"
rm -rf "$S"; mkdir -p "$S/orig" "$S/new"
cp -R "$REPO/gamecore" "$S/orig/gamecore"
cp -R "$REPO/gamecore" "$S/new/gamecore"
ABS=""; for f in $FILES; do ABS="$ABS $S/new/gamecore/$f"; done
# shellcheck disable=SC2086
python3 "$HERE/run.py" --tree "$S/new/gamecore" --gate "$S/orig/gamecore" --out "$S/run" -j 4 $ABS
# shellcheck disable=SC2086
python3 "$HERE/objcmp.py" --orig "$S/orig/gamecore" --new "$S/new/gamecore" --out "$S/run/objcmp.tsv" -j 4 $FILES
rm -rf "$EV"; mkdir -p "$EV"
cp "$S/run/report.tsv" "$S/run/gate.tsv" "$S/run/objcmp.tsv" "$EV/"
sed -e "s|$S/new/||g" -e "s|$S/orig/||g" -e "s|$S/run/||g" "$S/run/manifest.json" > "$EV/manifest.json"
printf 'file\tlines_before\tlines_after\tchars_before\tchars_after\tchars_saved_pct\n' > "$EV/stats.tsv"
for f in $FILES; do
  a="$S/orig/gamecore/$f"; b="$S/new/gamecore/$f"
  la=$(wc -l < "$a"); lb=$(wc -l < "$b"); ca=$(wc -c < "$a"); cb=$(wc -c < "$b")
  printf '%s\t%d\t%d\t%d\t%d\t%s\n' "gamecore/$f" $la $lb $ca $cb "$(echo "scale=1; 100*($ca-$cb)/$ca" | bc)" >> "$EV/stats.tsv"
  (cd "$S" && diff -u "orig/gamecore/$f" "new/gamecore/$f") > "$EV/$(echo "$f" | tr / _).diff" || true
done
cat "$EV/stats.tsv"
echo "evidence -> $EV"
