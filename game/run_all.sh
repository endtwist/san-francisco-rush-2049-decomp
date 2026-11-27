#!/bin/sh
# game/run_all.sh — run every game test suite in ONE build dir, print a
# pass/fail/skip table, exit nonzero if any suite fails.
#
# Suites (the subsystem layout): SUITES below — the hand-written subsystems' <subsystem>/test.sh
# (ai has none: a SKIP row, as before), the wave-1 port oracle tests/oracle/test.sh and the batch port
# oracles tests/oracle_<batch>/test.sh (one row and one timeout each; tests/oracle_all.sh runs them all).
# The subsystem directories that only hold ported functions (camera, cars, math ...) have no suite of their
# own: their functions are validated by the port oracles.
# Status per suite:
#   PASS  test.sh exited 0 (and printed a PASS line, or no verdict line at all)
#   SKIP  test.sh exited 0 and printed only SKIP lines as its verdict, or the
#         directory has no test.sh
#   FAIL  test.sh exited nonzero, or exceeded its timeout (rc=124)
# Logs: $GC_BUILD_DIR/logs/<suite>.log (default ${TMPDIR:-/tmp}/game-build;
#       "/" in a suite name becomes "-").
# Timeouts (seconds, wall clock, the whole process group is killed):
#   GC_TEST_TIMEOUT            default for every suite (900)
#   per-suite defaults below (measured cold-build times x ~2), each overridable
#   by GC_TEST_TIMEOUT_<suite> with "/" -> "_" (e.g. GC_TEST_TIMEOUT_tests_oracle_musyx=0
#   disables it); 0 disables.
# Options: -v      print each failing log in full
#          --lib   also build libgamecore.a via the Makefile (reported as "lib")
#          --build-only  compile and link every test program of every suite and run none (BUILD_ONLY=1 in the
#                  environment of each test.sh; a suite that builds reports "PASS <suite> (build only)")
#          --only S[,S..]  run only these suites (names as in the table)
#          -j N    run up to N suites at once (default GC_SUITE_JOBS, else 5; -j 1 = one after another).
#                  Suites that share build outputs run as one sequential chain (SUITE_CHAINS below);
#                  chains and single suites are started longest first (times of the previous run in
#                  $LOGS/.times, else the order in SUITE_ORDER). Each suite still gets its own timeout.
# Parallel safety: every suite builds into its own $GC_BUILD_DIR/<subdir>; the exceptions are chained:
#   tests/oracle -> battle         (battle/test/prod.sh rebuilds $GC_BUILD_DIR/ported lib)
#   audio -> tests/oracle_musyx    (tests/oracle_musyx/test.sh re-runs audio/test.sh into $GC_BUILD_DIR/audio)
GC_TREE=$(cd "$(dirname "$0")/." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -u
ROOT=$(cd "$(dirname "$0")" && pwd)
BUILD=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}
BUILD=$(echo "$BUILD" | sed 's#//*#/#g; s#/$##')
export GC_BUILD_DIR="$BUILD"
LOGS="$BUILD/logs"
# ccache (when installed): compilers resolve through its wrapper directory; one cache shared by every
# worktree of the repo (paths are rewritten relative to the repo root, the cwd is not hashed).
# GC_NO_CCACHE=1 turns it off.
if [ -z "${GC_NO_CCACHE:-}" ] && command -v ccache >/dev/null 2>&1; then
  CCL=$(dirname "$(command -v ccache)")/../opt/ccache/libexec
  [ -x "$CCL/cc" ] || CCL=/opt/homebrew/opt/ccache/libexec
  if [ -x "$CCL/cc" ]; then
    PATH="$CCL:$PATH"; export PATH
    CCACHE_BASEDIR=${CCACHE_BASEDIR:-$(cd "$ROOT/.." && git rev-parse --show-toplevel 2>/dev/null || cd "$ROOT/.." && pwd)}
    case "$CCACHE_BASEDIR" in */.claude/worktrees/*) CCACHE_BASEDIR=${CCACHE_BASEDIR%%/.claude/worktrees/*};; esac
    CCACHE_NOHASHDIR=1; export CCACHE_BASEDIR CCACHE_NOHASHDIR
  fi
fi
mkdir -p "$LOGS"
# the build dir belongs to this tree (tools/refactor/tree.sh gc_tree_claim: tools/playable/run refuses a dir of
# the other tree, whose objects make would link as they are)
if [ -f "$BUILD/.gc_tree" ] && [ "$(cat "$BUILD/.gc_tree")" != "$GC_TREE" ]; then
  echo "build dir $BUILD holds the objects of tree $(cat "$BUILD/.gc_tree"), not $GC_TREE: use another GC_BUILD_DIR" >&2; exit 2
fi
echo "$GC_TREE" > "$BUILD/.gc_tree"
BUILD_ONLY=${BUILD_ONLY:-0}; export BUILD_ONLY
VERBOSE=0; LIB=0; ONLY=""; JOBS=${GC_SUITE_JOBS:-5}
while [ $# -gt 0 ]; do
  case "$1" in
    -v) VERBOSE=1 ;; --lib) LIB=1 ;; --build-only) BUILD_ONLY=1; export BUILD_ONLY ;;
    --only) shift; ONLY=",${1:-},";;
    -j) shift; JOBS=${1:-1};;
    -j*) JOBS=${1#-j};;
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
    tests/oracle) echo 2700 ;;   # wave-1 oracle over ~22k case lines (+ regcheck)
    physics)      echo 2400 ;;   # physai oracle, single process
    tests/oracle_musyx) echo 3600 ;;   # 457 ports x real contexts + evidence + mixer
    tests/oracle_*) echo 1800 ;;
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
# a full run writes about 4 GB into the build dir; with little free space suites die mid-run
# (empty logs, missing results), so refuse up front
FREE_KB=$(df -Pk "$BUILD" 2>/dev/null | awk 'NR==2 {print $4}')
if [ -n "$FREE_KB" ] && [ "$FREE_KB" -lt 8000000 ]; then
  echo "run_all: only $((FREE_KB / 1024)) MB free on the build dir's disk ($BUILD); a full run needs about 8 GB. Delete old build dirs first." >&2
  exit 2
fi
T0=$(date +%s)
table=""
add_row() { table="$table$(printf '%-20s %-5s %s' "$1" "$2" "$3")
"; }

# the suites: the hand-written subsystems (ai has no test.sh: a SKIP row) and the port oracles
SUITES="ai audio battle boot core crash frontend hud physics race render track unlocks
        tests/oracle tests/oracle_loop tests/oracle_musyx tests/oracle_ui tests/oracle_vehicle tests/oracle_world"

# one suite: run it and record rc / seconds next to its log
run_one() {
  name=$1
  log="$LOGS/$(echo "$name" | tr '/' '-').log"
  to=$(suite_timeout "$name")
  start=$(date +%s)
  run_with_timeout "$to" sh "$ROOT/$name/test.sh" >"$log" 2>&1
  rc=$?
  echo "$rc" >"$log.rc"
  echo $(( $(date +%s) - start )) >"$log.secs"
}

SUITE_CHAINS="tests/oracle:battle audio:tests/oracle_musyx"
SUITE_ORDER="physics race boot tests/oracle frontend tests/oracle_loop audio tests/oracle_ui objects tests/oracle_vehicle render"

RUN=""
for name in $SUITES; do
  case "$ONLY" in "") ;; *",$name,"*) ;; *) continue ;; esac
  RUN="$RUN $name"
done
selected() { case " $RUN " in *" $1 "*) return 0;; esac; return 1; }
for name in $RUN; do
  log="$LOGS/$(echo "$name" | tr '/' '-').log"; rm -f "$log.rc" "$log.secs"
done

# Shared build outputs: tests/oracle, battle and render all build the production port library into
# $GC_BUILD_DIR/ported (game/runtime Makefile; game/battle/test/prod.sh; game/render/Makefile). Build it
# once here, before any suite starts, so the suites' own makes find it up to date instead of racing.
if [ "$JOBS" -gt 1 ]; then
  PRE="$LOGS/prebuild.log"
  if ! make -s -C "$ROOT/runtime" -j"$(sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 8)" \
       GC_BUILD_DIR="$BUILD" BUILD="$BUILD/ported" lib \
       $(for o in core/core.o core/test/rdram_mirror.o core/os_shim.o physics/pa_flag_reset.o physics/pa_input_smooth.o physics/pa_pre_sub.o; do echo "$BUILD/ported/host/$o"; done) >"$PRE" 2>&1; then
    echo "prebuild of the shared port library failed (see $PRE); running suites one at a time" >&2
    JOBS=1
  fi
fi

if [ "$JOBS" -le 1 ]; then
  for name in $RUN; do [ -f "$ROOT/$name/test.sh" ] && run_one "$name"; done
else
  # units: a chain (members run in order) or one suite; chained members only via their chain
  units=""
  for c in $SUITE_CHAINS; do
    u=""; for m in $(echo "$c" | tr ':' ' '); do selected "$m" && [ -f "$ROOT/$m/test.sh" ] && u="${u:+$u:}$m"; done
    [ -n "$u" ] && units="$units $u"
  done
  for name in $RUN; do
    [ -f "$ROOT/$name/test.sh" ] || continue
    case " $(echo "$SUITE_CHAINS" | tr ':' ' ') " in *" $name "*) continue;; esac
    units="$units $name"
  done
  # longest first: previous times if known, else SUITE_ORDER rank
  ordered=$(for u in $units; do
    t=0
    for m in $(echo "$u" | tr ':' ' '); do
      k=$(grep -E "^$m " "$LOGS/.times" 2>/dev/null | tail -1 | awk '{print $2}')
      if [ -z "$k" ]; then
        r=0; n=100; for o in $SUITE_ORDER; do r=$((r + 1)); [ "$o" = "$m" ] && n=$r; done
        k=$(( (100 - n) * 10 ))
      fi
      t=$((t + k))
    done
    echo "$t $u"
  done | sort -rn | awk '{print $2}')
  for u in $ordered; do
    while [ "$(jobs -p | wc -l)" -ge "$JOBS" ]; do sleep 1; done
    ( for m in $(echo "$u" | tr ':' ' '); do run_one "$m"; done ) &
  done
  wait
  # a suite whose process died without recording an exit code (killed, e.g. under memory pressure) is
  # re-run on its own instead of being reported as a failure
  for name in $RUN; do
    [ -f "$ROOT/$name/test.sh" ] || continue
    log="$LOGS/$(echo "$name" | tr '/' '-').log"
    if [ ! -f "$log.rc" ]; then
      echo "$name did not finish in the parallel run; re-running it alone" >&2
      echo "$name" >>"$LOGS/.reran"
      run_one "$name"
    fi
  done
fi

for name in $RUN; do
  t="$ROOT/$name/test.sh"
  if [ ! -f "$t" ]; then
    add_row "$name" "SKIP" "no test.sh"
    nskip=$((nskip + 1)); continue
  fi
  log="$LOGS/$(echo "$name" | tr '/' '-').log"
  to=$(suite_timeout "$name")
  rc=$(cat "$log.rc" 2>/dev/null || echo 1)
  secs=$(cat "$log.secs" 2>/dev/null || echo 0)
  echo "$name $secs" >>"$LOGS/.times.new"
  summary=$(grep -E '^(PASS|FAIL|SKIP)' "$log" | tail -1)
  [ -z "$summary" ] && summary=$(tail -1 "$log")
  if [ "$rc" -eq 124 ]; then
    add_row "$name" "FAIL" "TIMEOUT after ${secs}s (limit ${to}s)  $summary"
    nfail=$((nfail + 1))
    if [ $VERBOSE -eq 1 ]; then echo "===== $name ($log) ====="; cat "$log"; fi
  elif [ "$rc" -ne 0 ]; then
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
[ -f "$LOGS/.times.new" ] && { cat "$LOGS/.times" "$LOGS/.times.new" 2>/dev/null | awk '{t[$1]=$2} END{for(k in t) print k, t[k]}' >"$LOGS/.times.tmp"; mv "$LOGS/.times.tmp" "$LOGS/.times"; rm -f "$LOGS/.times.new"; }

if [ $LIB -eq 1 ]; then
  log="$LOGS/lib.log"
  if make -C "$ROOT" lib BUILD="$BUILD/lib" >"$log" 2>&1; then
    add_row "lib" "PASS" "$(tail -1 "$log")"; npass=$((npass + 1))
  else
    add_row "lib" "FAIL" "make lib failed, see $log"; nfail=$((nfail + 1))
    [ $VERBOSE -eq 1 ] && cat "$log"
  fi
fi

printf '%-20s %-5s %s\n' "suite" "state" "detail"
printf '%-20s %-5s %s\n' "-----" "-----" "------"
printf '%s' "$table"
echo "total: $npass pass, $nfail fail, $nskip skip   in $(( $(date +%s) - T0 ))s wall, $JOBS at once   (build: $BUILD, logs: $LOGS)"
[ $nfail -eq 0 ]
