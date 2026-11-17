#!/bin/sh
# tools/refactor/massrun.sh -- dry run of passes a-c over ALL of game's C, in
# scratch copies, with the determinism and idempotence proofs (docs/131 sec. 7).
#   tools/refactor/massrun.sh [SCRATCH]    (default: $TMPDIR/refactor-mass)
# game/ is only read. Steps (each from a fresh copy of game/):
#   ungated   all passes, no gate, -j 8; then objcmp over every changed file
#   A         all passes + object gate, -j 8
#   B         the same as A, -j 3 (different parallelism)
#   determinism: sha256 over the whole output tree of A and of B must be equal
#   idempotence: (1) the tool on the ungated output changes nothing;
#                (2) the gated pipeline on A's output (gate = A's output)
#                    changes nothing
# Summary -> SCRATCH/summary.txt; run dirs keep report/gate/manifest.
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
S="${1:-${TMPDIR:-/tmp}/refactor-mass}"
[ -x "$HERE/build/rush-rewrite" ] || "$HERE/build.sh"
rm -rf "$S"; mkdir -p "$S"
fresh() { rm -rf "$S/$1"; mkdir -p "$S/$1"; cp -R "$REPO/game" "$S/$1/game"; }
treehash() { (cd "$1" && find . -type f -name '*.c' | LC_ALL=C sort | xargs shasum -a 256) | shasum -a 256 | cut -d' ' -f1; }
fresh orig
fresh ungated
python3 "$HERE/run.py" --tree "$S/ungated/game" --out "$S/ungated/run" -j 8
python3 "$HERE/objcmp.py" --orig "$S/orig/game" --new "$S/ungated/game" --out "$S/ungated/run/objcmp.tsv" -j 8 \
  > "$S/ungated/run/objcmp.txt" || true
tail -1 "$S/ungated/run/objcmp.txt"
fresh A
python3 "$HERE/run.py" --tree "$S/A/game" --gate "$S/orig/game" --out "$S/A/run" -j 8
fresh B
python3 "$HERE/run.py" --tree "$S/B/game" --gate "$S/orig/game" --out "$S/B/run" -j 3
python3 "$HERE/objcmp.py" --orig "$S/orig/game" --new "$S/A/game" --out "$S/A/run/objcmp.tsv" -j 8 \
  > "$S/A/run/objcmp.txt" || true
# idempotence (1): the tool on its own (ungated) output
rm -rf "$S/idem1"; mkdir -p "$S/idem1"; cp -R "$S/ungated/game" "$S/idem1/game"
python3 "$HERE/run.py" --tree "$S/idem1/game" --out "$S/idem1/run" -j 8
# idempotence (2): the gated pipeline on A's output
rm -rf "$S/idem2"; mkdir -p "$S/idem2/ref" "$S/idem2/x"
cp -R "$S/A/game" "$S/idem2/ref/game"; cp -R "$S/A/game" "$S/idem2/x/game"
python3 "$HERE/run.py" --tree "$S/idem2/x/game" --gate "$S/idem2/ref/game" --out "$S/idem2/run" -j 8
{
  echo "orig      $(treehash "$S/orig/game")"
  echo "ungated   $(treehash "$S/ungated/game")"
  echo "A (-j 8)  $(treehash "$S/A/game")"
  echo "B (-j 3)  $(treehash "$S/B/game")"
  echo "idem1     $(treehash "$S/idem1/game")   (tool on ungated output; must equal ungated)"
  echo "idem2     $(treehash "$S/idem2/x/game")   (gated pipeline on A; must equal A)"
  echo "manifest output_tree_sha256: A $(python3 -c "import json;print(json.load(open('$S/A/run/manifest.json'))['output_tree_sha256'])") B $(python3 -c "import json;print(json.load(open('$S/B/run/manifest.json'))['output_tree_sha256'])")"
  cmp -s "$S/A/run/report.tsv" "$S/B/run/report.tsv" && echo "report.tsv A == B" || echo "report.tsv A != B"
  cmp -s "$S/A/run/gate.tsv" "$S/B/run/gate.tsv" && echo "gate.tsv A == B" || echo "gate.tsv A != B"
  echo "ungated objcmp: $(tail -1 "$S/ungated/run/objcmp.txt")"
  echo "gated objcmp:   $(tail -1 "$S/A/run/objcmp.txt")"
} | tee "$S/summary.txt"
# evidence for docs/131 (the rewritten trees themselves are not kept)
if [ -n "${EVIDENCE:-}" ]; then
  mkdir -p "$EVIDENCE"
  cp "$S/summary.txt" "$EVIDENCE/summary.txt"
  for r in ungated A B; do
    sed "s|$S/||g" "$S/$r/run/manifest.json" > "$EVIDENCE/manifest_$r.json"
  done
  cp "$S/A/run/report.tsv" "$EVIDENCE/report.tsv"; cp "$S/A/run/gate.tsv" "$EVIDENCE/gate.tsv"
  cp "$S/ungated/run/objcmp.tsv" "$EVIDENCE/objcmp_ungated.tsv"; cp "$S/A/run/objcmp.tsv" "$EVIDENCE/objcmp_gated.tsv"
fi
