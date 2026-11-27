#!/bin/bash
# Mutation check for the race tests.
# Builds the race tests against MUTATED COPIES of game/race/race.c in a
# temp dir (the real source is never edited) and reports, per mutation,
# whether test_race (emulator replay) and oracle_race (ROM-vs-C on synthetic
# states) catch it. Exit 0 iff every mutation marked "must fail" is caught by
# at least one test and the known-unobservable mutation survives as expected.
set -u
R=$(cd "$(dirname "$0")/../.." && pwd)
G=$R/game
T=$(mktemp -d "${TMPDIR:-/tmp}/race_mut.XXXXXX")
trap 'rm -rf "$T"' EXIT
mkdir -p "$T/race/test" "$T/race/fixtures"
ln -s "$G/core" "$T/core"
cp "$G/race/race.h" "$T/race/"
cp "$G/race/test_race.c" "$T/race/"
cp "$G/race/test/oracle_race.c" "$G/race/test/mipsi.c" "$G/race/test/mipsi.h" "$T/race/test/"
CC=${CC:-cc}
# the production libraries (native state, platform kernel, registry, the boot layer the ports name): linked as game/race/test.sh links them
LB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}
make -s -C "$G/runtime" lib GC_BUILD_DIR="$LB" >/dev/null
make -s -C "$G" lib BUILD="$LB/lib" >/dev/null
PPRT="$G/runtime/pp_registry.c $G/runtime/pp_fallback_stub.c $G/race/test/pp_empty_registry.c"
PPINC="-I$G/core -I$G -I$G/runtime"
PROD_LIBS="$LB/ported/libgamecore_ported.a $LB/lib/libgamecore.a $G/core/pi_map.c"
TRACE=${RACE_TRACE:-/tmp/m64-race/trace_race1.bin}
ATRACE=${RACE_ATTRACT_TRACE:-/tmp/m64-race/trace_attract.bin}

# name | expectation (fail|survive) | python replacement (old -> new, must match once)
run_one() {
  local name=$1 expect=$2 old=$3 new=$4
  python3 - "$G/race/race.c" "$T/race/race.c" "$old" "$new" <<'EOF' || { echo "MUTATION $name: pattern not found exactly once"; return 2; }
import sys
src, dst, old, new = sys.argv[1:5]
s = open(src).read()
if s.count(old) != 1: sys.exit(1)
open(dst, 'w').write(s.replace(old, new))
EOF
  local f="-std=c11 -O2 -ffp-contract=off -w"
  $CC $f $PPINC -o "$T/tr" "$T/race/test_race.c" "$T/race/race.c" $PPRT "$G/core/core.c" "$G/core/test/rdram_mirror.c" $PROD_LIBS -lz -lm -lpthread || return 2
  $CC $f $PPINC -o "$T/or" "$T/race/test/oracle_race.c" "$T/race/test/mipsi.c" "$T/race/race.c" $PPRT "$G/core/core.c" "$G/core/test/rdram_mirror.c" $PROD_LIBS -lz -lm -lpthread || return 2
  "$T/tr" "$G/race/fixtures/race1_events.fix" "$TRACE" "$G/race/fixtures/attract_events.fix" "$ATRACE" >/dev/null 2>&1; local a=$?
  "$T/or" "$G/race/fixtures/oracle_base.fix" >/dev/null 2>&1; local b=$?
  local caught=no
  [ $a -ne 0 ] || [ $b -ne 0 ] && caught=yes
  printf '%-34s replay:%-4s oracle:%-4s caught:%-3s expected:%s\n' "$name" \
    "$([ $a -ne 0 ] && echo FAIL || echo pass)" "$([ $b -ne 0 ] && echo FAIL || echo pass)" "$caught" "$expect"
  if [ "$expect" = fail ] && [ $caught = no ]; then return 1; fi
  if [ "$expect" = survive ] && [ $caught = yes ]; then return 1; fi
  return 0
}

rc=0
run_one none survive 'void race_rank_update(void)' 'void race_rank_update(void)' || rc=1
run_one arm-write-deleted fail \
'        gc_rs16(h + CPH_BEFORE) == gc_rs16(car + CAR_LAST_CP))
        gc_w8(car + CAR_LAPARMED, 1);' \
'        gc_rs16(h + CPH_BEFORE) == gc_rs16(car + CAR_LAST_CP))
        (void)0;' || rc=1
run_one arm-cond-next-cp fail \
'gc_rs16(h + CPH_BEFORE) == gc_rs16(car + CAR_LAST_CP))' \
'gc_rs16(h + CPH_BEFORE) == gc_rs16(car + CAR_NEXT_CP))' || rc=1
run_one rank-tie-le fail 'if (dist[list[best]] < dist[list[j]]) best = j;' 'if (dist[list[best]] <= dist[list[j]]) best = j;' || rc=1
# The triple-XOR swap zeroes list[i] when best == i; list[i] is never read
# again, so a plain swap is behaviourally identical: expected to SURVIVE.
run_one rank-xor-to-plain-swap survive \
'        list[best] ^= list[i];
        list[i] ^= list[best];
        list[best] ^= list[i];' \
'        { s16 tmp = list[best]; list[best] = list[i]; list[i] = tmp; }' || rc=1
run_one split-show-5s fail 'gc_wf32(RACE_G_SPLIT_SHOW + o, 6.0f);' 'gc_wf32(RACE_G_SPLIT_SHOW + o, 5.0f);' || rc=1
run_one best-lap-not-kept fail '        gc_wf32(RACE_G_BEST_LAP + (u32)slot * 4u, gc_rf32(p));' '        (void)0;' || rc=1
run_one laps-left-banner-id fail 'now + 0x4F, 0x50);' 'now + 0x4E, 0x50);' || rc=1
exit $rc
