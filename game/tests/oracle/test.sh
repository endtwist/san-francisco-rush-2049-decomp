#!/bin/sh
# game/tests/oracle/test.sh — validation gate of the mechanically ported functions
# (; gate rules ). Runs from any cwd; picked up by game/run_all.sh.
#
#  1. builds the production library (libgamecore_ported.a: generated + override
#     ports, registry, loud-stub fallback) and runs the production smoke test;
#  2. builds the validation oracle (rt/oracle.c: same objects + ROM-in-mipsi
#     fallback + hand-port adapters);
#  3. gathers EVERY gating case source (tools/port/gather_cases.py): test/cases.txt
#     plus every coverage/*/cases*.txt (real captures, entry captures, direct calls
#     on real dumps, perturbed/variant states, bounded loop differentials), with the
#     perturbed dumps materialized first; missing dumps -> SKIP lines, counted;
#  4. runs the ROM-vs-port differential over all of them, sharded by function over
#     the CPUs (caller frame replicated per function from the ROM disassembly,
#     caller stack frames compared, IPA capture maps test/capture_maps.txt);
#  5. prints evidence: a function reaches V1 only if the ROM wrote >0 compared
#     bytes in some differential (or returns a varying value with no stores/calls);
#     an all-pass function without that is VACUOUS and is NOT counted as a pass;
#     the headline VALIDATED count is V2+ (>=80 % ROM branch outcomes, >=2 dumps),
#     with V1 / V2 / V3 reported separately (tools/port/report.py, wave 1 + wave 2);
#  6. exits nonzero on any FAIL not listed in known_failures.txt. The coverage
#     *finding*/*failing* case files gate too: a disagreement there fails unless
#     its line carries xfail=TAG and known_failures.txt lists NAME@TAG.
#
# Options: --mutation  also run the executed-line mutation pass over every
#                      VALIDATED function (tools/port/mutgate.py; ~30-60 min);
#          MUT_PER=N   mutants per function for --mutation (default 8).
# Env: PP_NATIVE=1 also runs every case natively (informational).
#      PP_ORACLE_ARGS="-v" for per-differential output. JOBS=N shard count.
#      PP_CASE_SECONDS=N CPU seconds one C-side run may take before the oracle fails it
#      (rt/mipsi.c watchdog, default 60, 0 = off; ).
#      M64CTL (default $ROOT/dumps/m64ctl, else /tmp/m64ctl), W2CAP locate the big emulator dumps.
#      GC_BUILD_DIR (default $TMPDIR/game-build) for build outputs.
GC_TREE=$(cd "$(dirname "$0")/../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -u
case "${1:-}" in --build-only) BUILD_ONLY=1; shift;; esac; BUILD_ONLY=${BUILD_ONLY:-0}   # --build-only / BUILD_ONLY=1: compile and link every program, run none
D=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$D/../../.." && pwd)
P="$GC_TREE/runtime"   # the production port library and the wave-1 validation builds (runtime/Makefile)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}
GCB=$(echo "$GCB" | sed 's#//*#/#g; s#/$##')
export GC_BUILD_DIR="$GCB"
B="$GCB/ported"
mkdir -p "$B"
NCPU=$( (sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 4) | head -1); M=${GC_MAX_JOBS:-4}; [ "$NCPU" -gt "$M" ] && NCPU=$M   # min(ncpu, GC_MAX_JOBS=4), 
JOBS=${JOBS:-$NCPU}
MUT=0
for a in "$@"; do case "$a" in --mutation) MUT=1;; *) echo "usage: test.sh [--mutation]"; exit 2;; esac; done

if [ ! -f "$D/sources.mk" ] || [ ! -f "$D/registry.c" ]; then
  echo "FAIL ported: tests/oracle/sources.mk or registry.c missing"; exit 1
fi

echo "== build (production lib + smoke test) =="
if ! make -s -C "$P" -j"$NCPU" BUILD="$B" lib >"$B/build.log" 2>&1; then
  tail -30 "$B/build.log"; echo "FAIL ported: production library build failed ($B/build.log)"; exit 1
fi
tail -1 "$B/build.log"
if nm "$B/libgamecore_ported.a" 2>/dev/null | grep -q 'mipsi_'; then
  echo "FAIL ported: production library references mipsi (ROM fallback leaked into production)"; exit 1
fi
if [ "$BUILD_ONLY" = 1 ]; then
  # build only: the production smoke program, the registry checker, the watchdog self-test and the validation oracle
  if ! make -s -C "$P" -j"$NCPU" BUILD="$B" "$B/prodcheck" "$B/regcheck" oracle >"$B/build_oracle.log" 2>&1 \
     || ! cc -O2 -std=gnu11 -fwrapv -I"$P" -I"$P/test" -o "$B/wd_selftest" "$D/test/wd_selftest.c" "$P/test/mipsi.c" -lm >"$B/wd_selftest.log" 2>&1; then
    tail -30 "$B/build_oracle.log" "$B/wd_selftest.log"; echo "FAIL ported: build-only (logs in $B)"; exit 1
  fi
  echo "PASS ported (build only)"; exit 0
fi
if ! make -s -C "$P" BUILD="$B" prodcheck 2>&1 | tee "$B/prodcheck.log" | grep -v '^STUB:'; then :; fi
grep -q '^PASS ported production smoke test' "$B/prodcheck.log" || { echo "FAIL ported: production smoke test"; exit 1; }
echo "== registry conflict check (: merged registry, hand lanes, call signatures, IPA maps) =="
grep -E '^merge:' "$P/merge.log"
make -s -C "$P" BUILD="$B" regcheck >"$B/regcheck_make.log" 2>&1; rcr=$?
grep -E '^(PASS|ERROR|regcheck)' "$B/regcheck_make.log"
[ $rcr -eq 0 ] || { echo "FAIL ported: registry conflict check (log: $B/regcheck_make.log)"; exit 1; }

echo "== void-return class against the ROM (tools/port/voidret.py, references/race-rules.md) =="
python3 "$ROOT/tools/port/voidret.py" "$B/dispatch.tsv" >"$B/voidret.log" 2>&1; rcv=$?
tail -1 "$B/voidret.log"
[ $rcv -eq 0 ] || [ $rcv -eq 2 ] || { cat "$B/voidret.log"; echo "FAIL ported: a void port returns a value in the ROM (log: $B/voidret.log)"; exit 1; }

echo "== wave-2 integration overrides (overrides/wave2) =="
sh "$D/test/w2ovr.sh" >"$B/w2ovr.log" 2>&1; w2r=$?
grep -E '^(PASS|FAIL|w2ovr)' "$B/w2ovr.log"
[ $w2r -eq 0 ] || { echo "FAIL ported: wave-2 integration override validation (log: $B/w2ovr.log)"; exit 1; }

echo "== per-case C-side watchdog (rt/mipsi.c, PP_CASE_SECONDS; ) =="
if ! cc -O2 -std=gnu11 -fwrapv -I"$P" -I"$P/test" -o "$B/wd_selftest" "$D/test/wd_selftest.c" "$P/test/mipsi.c" -lm >"$B/wd_selftest.log" 2>&1 \
   || ! "$B/wd_selftest" >>"$B/wd_selftest.log" 2>&1; then
  cat "$B/wd_selftest.log"; echo "FAIL ported: watchdog self-test"; exit 1
fi
grep -E '^(PASS|FAIL)' "$B/wd_selftest.log"

echo "== build (validation oracle) =="
if ! make -s -C "$P" -j"$NCPU" BUILD="$B" oracle >"$B/build_oracle.log" 2>&1; then
  tail -30 "$B/build_oracle.log"; echo "FAIL ported: oracle build failed ($B/build_oracle.log)"; exit 1
fi

# the archived emulator dumps (dumps/m64ctl) are preferred over /tmp
if [ -z "${M64CTL:-}" ]; then
  if [ -d "$ROOT/dumps/m64ctl" ]; then M64CTL="$ROOT/dumps/m64ctl"; else M64CTL=/tmp/m64ctl; fi
fi
export M64CTL ROOT
[ -d "$M64CTL" ] || echo "SKIP: $M64CTL missing — cases on emulator dumps are skipped (counted below)"
echo "== materialize perturbed dumps (coverage/1 patches, coverage/2 variants) =="
python3 "$D/coverage/1/tools/materialize.py" "$GCB/cov1/patched" >"$B/materialize.log" 2>&1 \
  || echo "SKIP: coverage/1 materialize failed ($B/materialize.log): its \${COV1_PATCHED} lines are skipped"
python3 "$D/coverage/2/tools/variants.py" >>"$B/materialize.log" 2>&1 \
  || echo "SKIP: coverage/2 variants.py failed ($B/materialize.log): its \${COV2VAR} lines are skipped"
python3 "$ROOT/tools/port/gather_cases.py" "$B/cases_all.txt" "$B/shard_fns." "$JOBS" || { echo "FAIL ported: gather_cases"; exit 1; }

echo "== oracle: every ported function x every gating context ($JOBS shards) =="
EXTRA=""
[ "${PP_NATIVE:-0}" = 1 ] && EXTRA="-n"
rm -f "$B"/shard*.log "$B"/shard*.tsv "$B"/shard*.rc "$B"/shard*.cov
i=0
while [ $i -lt "$JOBS" ]; do
  F=$(cat "$B/shard_fns.$i")
  if [ -n "$F" ]; then
    ( "$B/oracle" "$B/cases_all.txt" -k "$D/known_failures.txt" -a "$D/test/ipa_maps.txt" -A "$D/test/capture_maps.txt" -s "$D/test/os_stubs.txt" \
        -z "$ROOT/tools/port/data/fninfo.tsv" -f "$F" -r "$B/shard$i.tsv" -C "$B/shard$i.cov" -x -q $EXTRA ${PP_ORACLE_ARGS:-} \
        >"$B/shard$i.log" 2>&1; echo $? >"$B/shard$i.rc" ) &
  fi
  i=$((i + 1))
done
wait
head -1 "$B/shard0.tsv" >"$B/report.tsv"
for t in "$B"/shard*.tsv; do tail -n +2 "$t"; done | sort -t"$(printf '\t')" -k2,2 >>"$B/report.tsv"
cat "$B"/shard*.cov >"$B/branches_unexecuted.txt" 2>/dev/null
cat "$B"/shard*.log >"$B/oracle.log"
grep -E '^(FAIL|KFAIL|XPASS|XCHECK|XFAILCASE|XFAIL-TAG) ' "$B/oracle.log" | grep -v ' ported oracle' | sort -k2,2
rc=0
for r in "$B"/shard*.rc; do [ "$(cat "$r")" = 0 ] || rc=1; done
awk -F'\t' -v total="$(grep -c '^    &pp_info_' "$D/registry.c")" 'NR > 1 { v[$4]++; dp += $5; dt += $6; inv += $12; sk += $26 }
  END { printf "functions: %d ported | %d PASS with ROM-written bytes (V1+; %d XPASS) | %d FAIL | %d KFAIL (known) | %d VACUOUS (not counted) | %d UNTESTED | V1+ %d/%d = %.1f%% (headline VALIDATED = V2+: see the project table below)\n",
          total, v["PASS"] + v["XPASS"], v["XPASS"], v["FAIL"], v["KFAIL"], v["VACUOUS"], total - v["PASS"] - v["XPASS"] - v["FAIL"] - v["KFAIL"] - v["VACUOUS"], v["PASS"] + v["XPASS"], total, 100.0 * (v["PASS"] + v["XPASS"]) / total;
        printf "differentials: %d pass, %d fail, %d invalid (REF faulted); %d case lines skipped (dump missing)\n", dp, dt - dp, inv, sk }' "$B/report.tsv"
# : a hand port wins over the generated one in production only where it
# agrees with the ROM on every -x cross-check line; a diverging hand entry must
# be demoted (removed from its lane's table) or fixed
if grep -q '^XCHECK.*(DIVERGES)' "$B/oracle.log"; then
  grep '^XCHECK.*(DIVERGES)' "$B/oracle.log"
  echo "FAIL ported: hand port(s) above disagree with the ROM but win production dispatch"; rc=1
fi
grep -h '^hand-port cross-check' "$B"/shard*.log | awk '{c += $3; a += $6} END {if (c) printf "hand-port cross-check: %d functions compared, %d agree on every input\n", c, a}'
echo "per-function report: $B/report.tsv   unexecuted ROM branches: $B/branches_unexecuted.txt   log: $B/oracle.log"
echo "== project-wide evidence (tools/port/report.py) =="
python3 "$ROOT/tools/port/report.py" --short || true
if [ $MUT = 1 ]; then
  echo "== mutation pass over every VALIDATED function (tools/port/mutgate.py) =="
  python3 "$ROOT/tools/port/mutgate.py" --per "${MUT_PER:-8}" --jobs "$NCPU" || rc=1
  python3 "$ROOT/tools/port/report.py" --short || true
fi
if [ $rc -ne 0 ]; then echo "FAIL ported oracle: unexpected FAIL (not in known_failures.txt)"; exit 1; fi
echo "PASS ported oracle (VACUOUS functions are reported, never counted as validated)"
exit 0
