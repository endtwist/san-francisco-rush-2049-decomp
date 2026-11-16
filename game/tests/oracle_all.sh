#!/bin/sh
# gamecore/wave2/test.sh — runs every wave-2 batch suite (gamecore/wave2/*/test.sh)
# in sequence; exits nonzero if any batch fails. gamecore/run_all.sh does NOT
# call this aggregate: it runs each batch as its own row with its own timeout
# (docs/071 sec. 5). Logs: $GC_BUILD_DIR/logs/wave2-<batch>.log.
GC_TREE=$(cd "$(dirname "$0")/.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
here=$(cd "$(dirname "$0")" && pwd)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}
GCB=$(echo "$GCB" | sed 's#//*#/#g; s#/$##')
export GC_BUILD_DIR="$GCB"
mkdir -p "$GCB/logs"
rc=0
for t in "$here"/oracle_*/test.sh; do   # the batch oracles (tests/oracle_<batch>; docs/133)
  b=$(basename "$(dirname "$t")")
  log="$GCB/logs/wave2-$b.log"
  if sh "$t" >"$log" 2>&1; then
    echo "PASS wave2/$b ($(grep -c PASS "$log") PASS lines)"
  else
    echo "FAIL wave2/$b (log: $log)"; tail -5 "$log"; rc=1
  fi
done
exit $rc
