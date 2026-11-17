#!/bin/bash
# tools/gate/app_selftest.sh — the app gate (docs/061 P7). Every lane gate includes it.
#
#   GC_BUILD_DIR=/tmp/<key>-build6 tools/gate/app_selftest.sh [--quick]
#
# 1. builds the app's gamecore library into $GC_BUILD_DIR
#    (Rush2049-Mac/scripts/build_gamecore.sh -> Rush2049-Mac/.gamecore-game/libgamecore_app.a)
#    and the app (swift build);
# 2. swift test;
# 3. RUSH_SELFTEST = physics, walls, interp, framesync, hleinterp, audio
#    (each one process, exit code = verdict);
# 4. tools/gate/main_thread_oracle.sh (gcb's main-thread handler vs the ROM's
#    world_trigger_activate in mipsi) and, when the archived live pairs exist
#    locally (dumps/render/app_b8/interp), tools/render/test_blend_mid.
# Logs: $GC_BUILD_DIR/gate/app_selftest/<step>.txt. Exit 0 iff every step passed;
# the summary lists each step's verdict and its last line.
# --quick: skip hleinterp and audio (the two slow self-tests); never for a gate.
set -u
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
. "$ROOT/tools/refactor/tree.sh"   # GC_TREE -> GC (default game; a scratch copy: tools/refactor/tree.sh)
APP="$ROOT/Rush2049-Mac"
: "${GC_BUILD_DIR:?set GC_BUILD_DIR (e.g. /tmp/<key>-build6)}"
export GC_BUILD_DIR
gc_tree_claim "$GC_BUILD_DIR"   # its objects belong to one tree (tools/refactor/tree.sh)
LOG="$GC_BUILD_DIR/gate/app_selftest"; mkdir -p "$LOG"
QUICK=0; [ "${1:-}" = "--quick" ] && QUICK=1
fails=0; summary=""
step() {   # step NAME LOGFILE CMD...
  local name="$1" log="$2"; shift 2
  local t0=$(date +%s)
  "$@" > "$log" 2>&1
  local rc=$? t1=$(date +%s)
  local last=$(grep -v '^\s*$' "$log" | tail -1 | cut -c1-160)
  if [ $rc = 0 ]; then summary+="PASS  $name ($((t1-t0)) s): $last"$'\n'
  else summary+="FAIL  $name (exit $rc, $((t1-t0)) s): $last"$'\n'; fails=$((fails+1)); fi
  printf '%s %s\n' "$([ $rc = 0 ] && echo PASS || echo FAIL)" "$name" >&2
  return $rc
}

# 1. build (a failed build ends the gate: nothing below would test this tree)
if ! step "build gamecore -> $GC_BUILD_DIR" "$LOG/build_gamecore.txt" "$APP/scripts/build_gamecore.sh"; then printf '%s' "$summary"; exit 1; fi
if ! step "swift build" "$LOG/swift_build.txt" bash -c "cd '$APP' && swift build"; then printf '%s' "$summary"; exit 1; fi
# the resources folder the app serves cartridge reads from (never committed; made once)
if ! grep -q 'consumed$' "$APP/Resources/data/MANIFEST.txt" 2>/dev/null; then
  step "make_resources" "$LOG/make_resources.txt" python3 "$ROOT/tools/playable/make_resources.py" "$APP/Resources"
fi
BIN="$APP/.build/debug/Rush2049"

# 2. swift test
step "swift test" "$LOG/swift_test.txt" bash -c "cd '$APP' && swift test > '$LOG/swift_test_raw.txt' 2>&1; rc=\$?; cat '$LOG/swift_test_raw.txt'; grep -m1 'Executed' '$LOG/swift_test_raw.txt'; exit \$rc"

# 3. in-app self-tests
TESTS="physics walls interp framesync hleinterp audio"
[ $QUICK = 1 ] && TESTS="physics walls interp framesync"
for t in $TESTS; do
  step "RUSH_SELFTEST=$t" "$LOG/selftest_$t.txt" env RUSH_SELFTEST=$t "$BIN"
done

# 4. ROM oracle of the main-thread model; mid-point blend vs the independent reference
step "main_thread_oracle" "$LOG/main_thread_oracle.txt" "$ROOT/tools/gate/main_thread_oracle.sh"
if ls "$ROOT"/dumps/render/app_b8/interp/*_live_a.bin.gz >/dev/null 2>&1; then
  if make -s -C "$GC/render" blendmid >"$LOG/blendmid_build.txt" 2>&1; then
    for a in "$ROOT"/dumps/render/app_b8/interp/*_live_a.bin.gz; do
      v=$(basename "$a" _live_a.bin.gz)
      step "test_blend_mid $v" "$LOG/blendmid_$v.txt" "$GC_BUILD_DIR/render/test_blend_mid" "$a" "${a%_a.bin.gz}_b.bin.gz"
    done
  else summary+="FAIL  test_blend_mid build: $(tail -1 "$LOG/blendmid_build.txt")"$'\n'; fails=$((fails+1)); fi
else
  summary+="SKIP  test_blend_mid (no archived live pairs in dumps/render/app_b8/interp)"$'\n'
fi

printf '\n%s' "$summary"
if [ $fails = 0 ]; then echo "app_selftest: ALL PASS (logs $LOG)"; exit 0; fi
echo "app_selftest: $fails step(s) FAILED (logs $LOG)"; exit 1
