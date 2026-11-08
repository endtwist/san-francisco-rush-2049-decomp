#!/bin/sh
# gamecore/run_all.sh — run every gamecore/*/test.sh, print a pass/fail/skip
# table, exit nonzero if any subsystem fails. Owned by the core workstream
# (docs/041).
#
# Status per subsystem:
#   PASS  test.sh exited 0
#   SKIP  test.sh exited 0 and printed only SKIP lines as its verdict
#         (no "PASS" line), or the directory has no test.sh
#   FAIL  test.sh exited nonzero (or timed out)
# Logs: $GC_BUILD_DIR/logs/<subsystem>.log (default ${TMPDIR:-/tmp}/gamecore-build).
# Options: -v  print each failing log in full.
#          --lib also build libgamecore.a via the Makefile (reported as "lib").
set -u
ROOT=$(cd "$(dirname "$0")" && pwd)
BUILD=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/gamecore-build}
BUILD=$(echo "$BUILD" | sed 's#//*#/#g; s#/$##')
export GC_BUILD_DIR="$BUILD"
LOGS="$BUILD/logs"
mkdir -p "$LOGS"
VERBOSE=0; LIB=0
for a in "$@"; do
  case "$a" in -v) VERBOSE=1 ;; --lib) LIB=1 ;; *) echo "unknown option $a" >&2; exit 2 ;; esac
done

# per-test timeout (seconds); 0 disables
TIMEOUT=${GC_TEST_TIMEOUT:-900}
run_with_timeout() {
  if [ "$TIMEOUT" -gt 0 ] && command -v timeout >/dev/null 2>&1; then
    timeout "$TIMEOUT" "$@"
  elif [ "$TIMEOUT" -gt 0 ] && command -v gtimeout >/dev/null 2>&1; then
    gtimeout "$TIMEOUT" "$@"
  else
    "$@"
  fi
}

npass=0; nfail=0; nskip=0
table=""
add_row() { table="$table$(printf '%-12s %-5s %s' "$1" "$2" "$3")
"; }

for dir in "$ROOT"/*/; do
  name=$(basename "$dir")
  t="$dir/test.sh"
  if [ ! -f "$t" ]; then
    add_row "$name" "SKIP" "no test.sh"
    nskip=$((nskip + 1)); continue
  fi
  log="$LOGS/$name.log"
  start=$(date +%s)
  run_with_timeout sh "$t" >"$log" 2>&1
  rc=$?
  secs=$(( $(date +%s) - start ))
  summary=$(grep -E '^(PASS|FAIL|SKIP)' "$log" | tail -1)
  [ -z "$summary" ] && summary=$(tail -1 "$log")
  if [ $rc -ne 0 ]; then
    add_row "$name" "FAIL" "rc=$rc ${secs}s  $summary"
    nfail=$((nfail + 1))
    if [ $VERBOSE -eq 1 ]; then echo "===== $name ($log) ====="; cat "$log"; fi
  elif grep -qE '^PASS' "$log"; then
    add_row "$name" "PASS" "${secs}s  $summary"
    npass=$((npass + 1))
  elif grep -qE '^SKIP' "$log"; then
    add_row "$name" "SKIP" "${secs}s  $summary"
    nskip=$((nskip + 1))
  else
    add_row "$name" "PASS" "${secs}s  (exit 0, no PASS line) $summary"
    npass=$((npass + 1))
  fi
done

if [ $LIB -eq 1 ]; then
  log="$LOGS/lib.log"
  if make -C "$ROOT" lib BUILD="$BUILD/lib" >"$log" 2>&1; then
    add_row "lib" "PASS" "$(tail -1 "$log")"; npass=$((npass + 1))
  else
    add_row "lib" "FAIL" "make lib failed, see $log"; nfail=$((nfail + 1))
    [ $VERBOSE -eq 1 ] && cat "$log"
  fi
fi

printf '%-12s %-5s %s\n' "subsystem" "state" "detail"
printf '%-12s %-5s %s\n' "---------" "-----" "------"
printf '%s' "$table"
echo "total: $npass pass, $nfail fail, $nskip skip   (logs: $LOGS)"
[ $nfail -eq 0 ]
