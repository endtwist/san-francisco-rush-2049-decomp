#!/bin/sh
# tools/refactor/bisect.sh -- which pass changes a file's object code? (docs/131)
#   bisect.sh ORIG_GAMECORE REL [pass ...]
# For each pass alone (default: stmtexpr casts parens hexfloat), rewrites a
# fresh scratch copy of ORIG_GAMECORE/REL with only that pass and runs
# objcmp.py on it. ORIG_GAMECORE is a pristine scratch copy of gamecore/.
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
ORIG="$(cd "$1" && pwd)"; REL="$2"; shift 2
PASSES="${*:-stmtexpr casts parens hexfloat}"
W="$(mktemp -d "${TMPDIR:-/tmp}/bisect.XXXXXX")"
for p in $PASSES; do
  rm -rf "$W/$p"; mkdir -p "$W/$p"; cp -R "$ORIG" "$W/$p/gamecore"
  python3 "$HERE/run.py" --tree "$W/$p/gamecore" --passes "$p" -j 1 "$W/$p/gamecore/$REL" >/dev/null
  printf '%-9s ' "$p"; python3 "$HERE/objcmp.py" --orig "$ORIG" --new "$W/$p/gamecore" -j 1 "$REL" | tail -1
done
echo "scratch: $W"
