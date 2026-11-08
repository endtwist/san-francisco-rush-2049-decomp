#!/bin/sh
# gamecore/wave2/test.sh — runs every wave-2 batch suite (gamecore/wave2/*/test.sh)
# so gamecore/run_all.sh gates them. Exits nonzero if any batch fails.
here=$(cd "$(dirname "$0")" && pwd)
rc=0
for t in "$here"/*/test.sh; do
  b=$(basename "$(dirname "$t")")
  if sh "$t" >/tmp/wave2-$b.log 2>&1; then
    echo "PASS wave2/$b ($(grep -c PASS /tmp/wave2-$b.log) PASS lines)"
  else
    echo "FAIL wave2/$b (log: /tmp/wave2-$b.log)"; tail -5 /tmp/wave2-$b.log; rc=1
  fi
done
exit $rc
