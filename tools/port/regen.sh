#!/bin/sh
# tools/port/regen.sh — ONE command that regenerates the whole matched-C port
# pipeline (docs/058). Run from any cwd.
#
#   regen.sh              functable -> gen/ (all functions, registry, sources.mk,
#                         manifest, groups) -> STATUS.md
#   regen.sh --discover   ... + re-run context discovery (test/cases.txt) —
#                         needed after adding dumps or when new functions port
#   regen.sh --test       ... + game/tests/oracle/test.sh (build + oracle)
#   regen.sh --all        = --discover --test
# Reads SFRush2049-decomp (read-only) and tools/plan/inventory/functions.csv.
echo 'retired: the generated port sources are ordinary files of game/ now (docs/133, docs/138); nothing regenerates them' >&2
exit 2
set -eu
H=$(cd "$(dirname "$0")" && pwd)
R=$(cd "$H/../.." && pwd)
DISCOVER=0; TEST=0
for a in "$@"; do
  case "$a" in
    --discover) DISCOVER=1 ;; --test) TEST=1 ;; --all) DISCOVER=1; TEST=1 ;;
    *) echo "usage: $0 [--discover] [--test] [--all]" >&2; exit 2 ;;
  esac
done
export PP_SCRATCH="${PP_SCRATCH:-${TMPDIR:-/tmp}/game-build/port}"
mkdir -p "$PP_SCRATCH"
echo "== functable =="; python3 -B "$H/functable.py"
echo "== generate ==";  python3 -B "$H/gen_all.py"
if [ $DISCOVER -eq 1 ] || [ ! -f "$R/game/tests/oracle/test/cases.txt" ]; then
  echo "== discover contexts =="; python3 -B "$H/discover.py"
fi
python3 -B "$H/status.py"
if [ $TEST -eq 1 ]; then
  echo "== test =="; sh "$R/game/tests/oracle/test.sh"
  python3 -B "$H/status.py"     # refresh STATUS.md with the oracle report
fi
