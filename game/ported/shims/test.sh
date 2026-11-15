#!/bin/sh
# gamecore/ported/shims/test.sh — validation of the host shims (docs/060).
# Runs from any cwd. Not picked up by gamecore/run_all.sh (one level deeper
# than gamecore/*/test.sh); gamecore/ported/test.sh may call it (owner's call).
#
#  1. regenerate-check: gen/*.c must equal what gen_shims.py produces now
#     (skipped with a note when clang / the decomp checkout are missing);
#  2. production library + shim smoke test (make shimcheck: no mipsi; chains
#     on fixture dumps must hit zero library stubs);
#  3. ROM-vs-shim oracle (make shimoracle): direct suites + captured real
#     calls from every (parent, dump) of ../test/cases.txt + native chains.
# Exit 0 iff all pass. GC_BUILD_DIR (default $TMPDIR/game-build) for
# outputs; M64CTL (default /tmp/m64ctl) for the emulator dumps (optional).
GC_TREE=$(cd "$(dirname "$0")/../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -u
D=$(cd "$(dirname "$0")" && pwd)
P=$(cd "$D/.." && pwd)
REPO=$(cd "$D/../../.." && pwd)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}
GCB=$(echo "$GCB" | sed 's#//*#/#g; s#/$##')
B="$GCB/ported"
mkdir -p "$B"
JOBS=$( (sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 4) | head -1); M=${GC_MAX_JOBS:-4}; [ "$JOBS" -gt "$M" ] && JOBS=$M   # min(ncpu, GC_MAX_JOBS=4), docs/070 batch 12
rc=0

echo "== shims: generated sources up to date =="
if command -v clang >/dev/null 2>&1 && [ -d "$REPO/SFRush2049-decomp/src/rom" ]; then
  T=$(mktemp -d "${TMPDIR:-/tmp}/ppshimgen.XXXXXX")
  cp -R "$D/gen" "$T/gen.before"
  if python3 -B "$D/gen_shims.py" >"$T/gen.log" 2>&1 && diff -r "$T/gen.before" "$D/gen" >/dev/null; then
    echo "PASS gen/ matches gen_shims.py ($(ls "$D/gen" | wc -l | tr -d ' ') files)"
  else
    cat "$T/gen.log"; echo "FAIL shims: gen/ differs from gen_shims.py output (or generation failed)"; rc=1
  fi
  rm -rf "$T"
else
  echo "SKIP: clang or SFRush2049-decomp missing — gen/ not re-derived"
fi

echo "== shims: production smoke test =="
if ! make -s -C "$P" -j"$JOBS" BUILD="$B" lib >"$B/shims_build.log" 2>&1; then
  tail -30 "$B/shims_build.log"; echo "FAIL shims: library build failed"; exit 1
fi
if nm "$B/libgamecore_ported.a" 2>/dev/null | grep -q 'mipsi_'; then
  echo "FAIL shims: production library references mipsi"; exit 1
fi
make -s -C "$P" BUILD="$B" shimcheck >"$B/shimcheck.log" 2>&1
grep -v '^STUB:' "$B/shimcheck.log"
grep -q '^PASS ported shims production smoke test' "$B/shimcheck.log" || { echo "FAIL shims: smoke test"; rc=1; }

echo "== shims: ROM-vs-shim oracle =="
if ! make -s -C "$P" -j"$JOBS" BUILD="$B" shimoracle >"$B/shimoracle_build.log" 2>&1; then
  tail -30 "$B/shimoracle_build.log"; echo "FAIL shims: oracle build failed"; exit 1
fi
M64CTL=${M64CTL:-/tmp/m64ctl}
[ -d "$M64CTL" ] || echo "SKIP: $M64CTL missing — captures/chains on emulator dumps skipped"
ROOT="$REPO" M64CTL="$M64CTL" "$B/shim_oracle" "$P/test/cases.txt" ${SHIM_ORACLE_ARGS:-} >"$B/shim_oracle.log" 2>&1
orc=$?
grep -E '^(PASS|FAIL|UNTESTED|HW|CHAIN|capture:|direct:|chains:|shims:|SKIP)' "$B/shim_oracle.log" | grep -v '^STUB'
grep -E '^  FAIL' "$B/shim_oracle.log" | head -20
[ $orc -eq 0 ] || rc=1
echo "full logs: $B/shimcheck.log $B/shim_oracle.log"
exit $rc
