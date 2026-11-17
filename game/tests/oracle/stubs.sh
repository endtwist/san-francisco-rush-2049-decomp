#!/bin/sh
# game/tests/oracle/stubs.sh — production stub inventory (docs/071 sec. 6):
# builds the production library + stubscan + regcheck in $GC_BUILD_DIR/ported,
# runs tools/port/stubs.py over every real dump and rewrites STUBS.md
# (--check: write only into the build dir).
GC_TREE=$(cd "$(dirname "$0")/../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -u
D=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$D/../.." && pwd)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}
GCB=$(echo "$GCB" | sed 's#//*#/#g; s#/$##')
export GC_BUILD_DIR="$GCB"
NCPU=$( (sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 4) | head -1); M=${GC_MAX_JOBS:-4}; [ "$NCPU" -gt "$M" ] && NCPU=$M   # min(ncpu, GC_MAX_JOBS=4), docs/070 batch 12
make -s -C "$D" -j"$NCPU" lib >/dev/null && make -s -C "$D" "$GCB/ported/stubscan" "$GCB/ported/regcheck" >/dev/null \
  || { echo "FAIL stubs: build"; exit 1; }
W=--write; [ "${1:-}" = "--check" ] && W=
python3 "$ROOT/tools/port/stubs.py" $W || { echo "FAIL stubs: stubs.py"; exit 1; }
echo "PASS stubs inventory"
