#!/bin/sh
# game/tests/oracle/stubs.sh — production stub inventory:
# builds the production library + stubscan + regcheck in $GC_BUILD_DIR/ported,
# runs tools/port/stubs.py over every real dump (the report goes into the build dir).
GC_TREE=$(cd "$(dirname "$0")/../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -u
D=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$D/../.." && pwd)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}
GCB=$(echo "$GCB" | sed 's#//*#/#g; s#/$##')
export GC_BUILD_DIR="$GCB"
NCPU=$( (sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 4) | head -1); M=${GC_MAX_JOBS:-4}; [ "$NCPU" -gt "$M" ] && NCPU=$M   # min(ncpu, GC_MAX_JOBS=4), 
make -s -C "$D" -j"$NCPU" lib >/dev/null && make -s -C "$D" "$GCB/ported/stubscan" "$GCB/ported/regcheck" >/dev/null \
  || { echo "FAIL stubs: build"; exit 1; }
python3 "$ROOT/tools/port/stubs.py" || { echo "FAIL stubs: stubs.py"; exit 1; }
echo "PASS stubs inventory"
