#!/bin/bash
# syncheck.sh FILES...: -fsyntax-only with the strict pointer/int diagnostics the call rewrites need; prints the error lines of each file.
cd "$(dirname "$0")/../.." || exit 1
rc=0
for f in "$@"; do
  out=$(cc -fsyntax-only -ferror-limit=0 -std=gnu11 -w -Werror=int-conversion -Werror=incompatible-pointer-types \
        -Werror=implicit-function-declaration -Igame/runtime -Igame/core -Igame -Igame/boot "$f" 2>&1 | grep -E "error" )
  if [ -n "$out" ]; then echo "== $f"; echo "$out" | head -${SYN_LINES:-6}; rc=1; fi
done
exit $rc
