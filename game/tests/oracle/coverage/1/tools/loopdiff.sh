#!/bin/sh
# coverage/1/tools/loopdiff.sh — build tools/loopdiff (bounded differential for
# never-returning functions) and run every case in coverage/1/cases_loop.txt.
# Line format: NAME DUMP STOPHEX K [stub=..] [poke=..] [ARG..]   (${ROOT} expanded)
# COV=1: link with the instrumented GROUP objects of build.sh (llvm-cov profile in
# $C/loop_prof/). Exit nonzero on any non-PASS.
GC_TREE=$(cd "$(dirname "$0")/../../../../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -u
D=$(cd "$(dirname "$0")" && pwd); C1=$(cd "$D/.." && pwd); P=$(cd "$C1/../.." && pwd); ROOT=$(cd "$P/../../.." && pwd)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/gcb-cov1}; GCB=$(echo "$GCB" | sed 's#//*#/#g; s#/$##')
B=$GCB/ported; C=$GCB/cov1; mkdir -p "$C"
make -s -C "$P" BUILD="$B" oracle >/dev/null 2>&1 || { echo "FAIL loopdiff: oracle build"; exit 1; }
CF="-O2 -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w -I$P/rt -I$ROOT/game/core -I$ROOT/game"
OBJS=$(make -s -C "$P" list | sed "s#\.c\$#.o#; s#^#$B/obj/#")
LINK=""
if [ "${COV:-0}" = 1 ]; then
  OBJS=$(for o in $OBJS; do c=$(echo "$o" | sed "s#^$B/obj/#$C/covobj/#"); [ -f "$c" ] && echo "$c" || echo "$o"; done)
  LINK="-fprofile-instr-generate -fcoverage-mapping"; EXE=$C/loopdiff_cov; mkdir -p "$C/loop_prof"
else EXE=$C/loopdiff; fi
cc $CF -c "$D/loopdiff.c" -o "$C/loopdiff.o" || exit 1
cc $LINK -o "$EXE" $OBJS "$B/obj/rt/pp_fallback_rom.o" "$B/obj/rt/mipsi.o" "$B/obj/hand/hand_adapters.o" \
  "$B/host/race/race.o" "$B/host/core/core.o" "$B/host/core/test/rdram_mirror.o" "$B/host/core/os_shim.o" "$C/loopdiff.o" -lz -lm || exit 1
rc=0; n=0; p=0
while read -r line; do
  case "$line" in ''|\#*) continue;; esac
  set -- $(echo "$line" | sed "s#\${ROOT}#$ROOT#g")
  n=$((n+1))
  if [ "${COV:-0}" = 1 ]; then LLVM_PROFILE_FILE="$C/loop_prof/l$n.profraw" "$EXE" "$@"; else "$EXE" "$@"; fi && p=$((p+1)) || rc=1
done < "$C1/cases_loop.txt"
echo "loopdiff: $p/$n PASS"
exit $rc
