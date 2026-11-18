#!/bin/sh
# tools/native/proof.sh [SCRATCH_DIR] -- the worked example of tools/native/diffcheck: three functions converted by hand
# (tools/native/proof/: player_state_set, race_clock_preset, tree_walk) against the generated native types (game/native/types.h)
# in a scratch copy of game/ (never in game/ itself), recorded, perturbed, checked and mutated. The state module is the generated
# serializer (game/native/native_ser.c + native_layout.c) behind harness/state_native.c.
#   tools/native/proof.sh                   scratch copy in $TMPDIR/native-proof
# Records the three functions over the 22 sessions first when $DC_CASES has none of them (about 3 minutes).
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
S=${1:-${TMPDIR:-/tmp}/native-proof}
S=$(echo "$S" | sed 's#//*#/#g; s#/$##')
rm -rf "$S"; mkdir -p "$S"
cp -R "$ROOT/game" "$S/game"
cp "$HERE/proof/player_state_set.c" "$HERE/proof/race_clock_preset.c" "$S/game/race/"
cp "$HERE/proof/tree_walk.c" "$S/game/memory/"
CASES=${DC_CASES:-${TMPDIR:-/tmp}/native-cases}
if ! ls "$CASES"/*/800C9158.dcc "$CASES"/*/800E762C.dcc "$CASES"/*/80098574.dcc >/dev/null 2>&1; then
  "$HERE/record_calls" --fn player_state_set,race_clock_preset,tree_walk --out "$CASES"
fi
STATE="--state $S/game/native/native_layout.c --state $S/game/native/native_ser.c --state $HERE/harness/state_native.c --tree $S/game --ref-tree $ROOT/game"
echo "== identity (the unconverted ports through the harness)"
"$HERE/diffcheck" --cases "$CASES" player_state_set race_clock_preset tree_walk
echo "== native, recorded cases (must pass)"
"$HERE/diffcheck" --cases "$CASES" --recorded-only $STATE player_state_set race_clock_preset tree_walk
echo "== native, recorded and perturbed cases (a perturbed case can lie outside the domain: player_state_set(-4, v) writes 4 bytes"
echo "== below its table in the original, which native code cannot reproduce)"
"$HERE/diffcheck" --cases "$CASES" --perturb 24 $STATE player_state_set race_clock_preset tree_walk || true
echo "== native, mutation"
"$HERE/diffcheck" --cases "$CASES" --mutate --per 12 $STATE player_state_set race_clock_preset tree_walk || true
echo "== a broken native function must fail: tree_walk visiting the second child first"
sed 's/tree_walk(arg0, n->child, count, fn);/tree_walk(arg0, n->next, count, fn);/' "$S/game/memory/tree_walk.c" > "$S/game/memory/tree_walk.c.new"
mv "$S/game/memory/tree_walk.c.new" "$S/game/memory/tree_walk.c"
if "$HERE/diffcheck" --cases "$CASES" $STATE tree_walk; then echo "ERROR: the broken function passed"; exit 1; else echo "(failed as it should)"; fi
