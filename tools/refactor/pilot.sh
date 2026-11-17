#!/bin/sh
# tools/refactor/pilot.sh -- phase-1 pilot of the rewriter (docs/131 sec. 6).
#   tools/refactor/pilot.sh [SCRATCH]     (default: $TMPDIR/refactor-pilot)
# Copies game/ twice into SCRATCH (orig/, new/; game/ itself is never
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
wave2/ui/overrides/input_init.c
ported/gen/render/ui_fill_rect.c
ported/gen/physics/physics_friction_apply.c
ported/gen/camera/viewport_scale.c
wave2/musyx/gen/profile_option_set.c
race/drone_catchup.c
ported/gen/game_loop/championship_standings.c
"
[ -x "$HERE/build/rush-rewrite" ] || "$HERE/build.sh"
rm -rf "$S"; mkdir -p "$S/orig" "$S/new"
cp -R "$REPO/game" "$S/orig/game"
cp -R "$REPO/game" "$S/new/game"
ABS=""; for f in $FILES; do ABS="$ABS $S/new/game/$f"; done
# shellcheck disable=SC2086
python3 "$HERE/run.py" --tree "$S/new/game" --gate "$S/orig/game" --out "$S/run" -j 4 $ABS
# shellcheck disable=SC2086
python3 "$HERE/objcmp.py" --orig "$S/orig/game" --new "$S/new/game" --out "$S/run/objcmp.tsv" -j 4 $FILES
rm -rf "$EV"; mkdir -p "$EV"
cp "$S/run/report.tsv" "$S/run/gate.tsv" "$S/run/objcmp.tsv" "$EV/"
sed -e "s|$S/new/||g" -e "s|$S/orig/||g" -e "s|$S/run/||g" "$S/run/manifest.json" > "$EV/manifest.json"
printf 'file\tlines_before\tlines_after\tchars_before\tchars_after\tchars_saved_pct\n' > "$EV/stats.tsv"
for f in $FILES; do
  a="$S/orig/game/$f"; b="$S/new/game/$f"
  la=$(wc -l < "$a"); lb=$(wc -l < "$b"); ca=$(wc -c < "$a"); cb=$(wc -c < "$b")
  printf '%s\t%d\t%d\t%d\t%d\t%s\n' "game/$f" $la $lb $ca $cb "$(echo "scale=1; 100*($ca-$cb)/$ca" | bc)" >> "$EV/stats.tsv"
  (cd "$S" && diff -u "orig/game/$f" "new/game/$f") > "$EV/$(echo "$f" | tr / _).diff" || true
done
cat "$EV/stats.tsv"
echo "evidence -> $EV"
