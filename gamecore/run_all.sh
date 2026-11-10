#!/bin/sh
# gamecore/run_all.sh — run every gamecore test suite in ONE build dir, print a
# pass/fail/skip table, exit nonzero if any suite fails (docs/041, docs/071).
#
# Suites: every gamecore/*/test.sh, except that gamecore/wave2 is SHARDED into
# its batches (gamecore/wave2/<batch>/test.sh, one row and one timeout each:
# the aggregate wave2/test.sh exceeded a 15-minute cap on a cold build dir).
# Status per suite:
#   PASS  test.sh exited 0 (and printed a PASS line, or no verdict line at all)
#   SKIP  test.sh exited 0 and printed only SKIP lines as its verdict, or the
#         directory has no test.sh
#   FAIL  test.sh exited nonzero, or exceeded its timeout (rc=124)
# Logs: $GC_BUILD_DIR/logs/<suite>.log (default ${TMPDIR:-/tmp}/gamecore-build;
#       "/" in a suite name becomes "-").
# Timeouts (seconds, wall clock, the whole process group is killed):
#   GC_TEST_TIMEOUT            default for every suite (900)
#   per-suite defaults below (measured cold-build times x ~2), each overridable
#   by GC_TEST_TIMEOUT_<suite> with "/" -> "_" (e.g. GC_TEST_TIMEOUT_wave2_musyx=0
#   disables it); 0 disables.
# Options: -v      print each failing log in full
#          --lib   also build libgamecore.a via the Makefile (reported as "lib")
#          --only S[,S..]  run only these suites (names as in the table)
set -u
ROOT=$(cd "$(dirname "$0")" && pwd)
BUILD=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/gamecore-build}
BUILD=$(echo "$BUILD" | sed 's#//*#/#g; s#/$##')
export GC_BUILD_DIR="$BUILD"
LOGS="$BUILD/logs"
mkdir -p "$LOGS"
VERBOSE=0; LIB=0; ONLY=""
while [ $# -gt 0 ]; do
  case "$1" in
    -v) VERBOSE=1 ;; --lib) LIB=1 ;;
    --only) shift; ONLY=",${1:-},";;
    *) echo "unknown option $1" >&2; exit 2 ;;
  esac
  shift
done

DEFAULT_TIMEOUT=${GC_TEST_TIMEOUT:-900}
suite_timeout() {
  v=$(echo "$1" | tr '/-' '__')
  eval "o=\${GC_TEST_TIMEOUT_$v:-}"
  if [ -n "$o" ]; then echo "$o"; return; fi
  case "$1" in
    ported)       echo 2700 ;;   # wave-1 oracle over ~22k case lines (+ regcheck)
    physics)      echo 2400 ;;   # physai oracle, single process
    wave2/musyx)  echo 3600 ;;   # 457 ports x real contexts + evidence + mixer
    wave2/*)      echo 1800 ;;
    race|objects|render) echo 1800 ;;
    *)            echo "$DEFAULT_TIMEOUT" ;;
  esac
}
# run "$@" with a wall-clock limit; the child gets its own process group so the
# sharded oracles it forks die with it. rc 124 = timed out.
run_with_timeout() {
  t=$1; shift
  if [ "$t" -le 0 ]; then "$@"; return $?; fi
  if command -v timeout >/dev/null 2>&1; then timeout -k 10 "$t" "$@"; return $?; fi
  if command -v gtimeout >/dev/null 2>&1; then gtimeout -k 10 "$t" "$@"; return $?; fi
  perl -e '$t = shift; $pid = fork; if (!$pid) { setpgrp(0, 0); exec @ARGV; exit 127 }
           $SIG{ALRM} = sub { kill "TERM", -$pid; sleep 5; kill "KILL", -$pid; exit 124 };
           alarm $t; waitpid($pid, 0); exit($? >> 8)' "$t" "$@"
}

npass=0; nfail=0; nskip=0
table=""
add_row() { table="$table$(printf '%-14s %-5s %s' "$1" "$2" "$3")
"; }

SUITES=""
for dir in "$ROOT"/*/; do
  name=$(basename "$dir")
  if [ "$name" = wave2 ]; then
    for b in "$ROOT"/wave2/*/; do [ -f "$b/test.sh" ] && SUITES="$SUITES wave2/$(basename "$b")"; done
  else
    SUITES="$SUITES $name"
  fi
done

for name in $SUITES; do
  case "$ONLY" in "") ;; *",$name,"*) ;; *) continue ;; esac
  t="$ROOT/$name/test.sh"
  if [ ! -f "$t" ]; then
    add_row "$name" "SKIP" "no test.sh"
    nskip=$((nskip + 1)); continue
  fi
  log="$LOGS/$(echo "$name" | tr '/' '-').log"
  to=$(suite_timeout "$name")
  start=$(date +%s)
  run_with_timeout "$to" sh "$t" >"$log" 2>&1
  rc=$?
  secs=$(( $(date +%s) - start ))
  summary=$(grep -E '^(PASS|FAIL|SKIP)' "$log" | tail -1)
  [ -z "$summary" ] && summary=$(tail -1 "$log")
  if [ $rc -eq 124 ]; then
    add_row "$name" "FAIL" "TIMEOUT after ${secs}s (limit ${to}s)  $summary"
    nfail=$((nfail + 1))
    if [ $VERBOSE -eq 1 ]; then echo "===== $name ($log) ====="; cat "$log"; fi
  elif [ $rc -ne 0 ]; then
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

printf '%-14s %-5s %s\n' "suite" "state" "detail"
printf '%-14s %-5s %s\n' "-----" "-----" "------"
printf '%s' "$table"
echo "total: $npass pass, $nfail fail, $nskip skip   (build: $BUILD, logs: $LOGS)"
[ $nfail -eq 0 ]
