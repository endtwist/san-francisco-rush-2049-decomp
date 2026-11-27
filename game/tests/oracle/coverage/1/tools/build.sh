#!/bin/sh
# coverage/1/tools/build.sh — build (outside the tree, in $GC_BUILD_DIR):
#   ported/oracle           the stock oracle (game/runtime/Makefile)
#   cov1/covtool            coverage-guided case selector (port objects of GROUP instrumented)
#   cov1/oracle_cov         the stock oracle.c linked with the same instrumented objects
#                           (LLVM_PROFILE_FILE -> llvm-cov line/branch report)
# GROUP (default unknown) = gen/<GROUP>/ subsystem directory.
GC_TREE=$(cd "$(dirname "$0")/../../../../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -eu
D=$(cd "$(dirname "$0")" && pwd); P=$(cd "$D/../../.." && pwd); ROOT=$(cd "$P/../../.." && pwd)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/gcb-cov1}; GROUP=${GROUP:-unknown}
B=$GCB/ported; C=$GCB/cov1; mkdir -p "$C/covobj"
JOBS=$(sysctl -n hw.ncpu 2>/dev/null || echo 8)
make -s -C "$P" -j"$JOBS" BUILD="$B" oracle >/dev/null
CF="-O2 -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w -I$P/rt -I$ROOT/game/core -I$ROOT/game"
PF="-fprofile-instr-generate -fcoverage-mapping"
SRCS=$(make -s -C "$P" list)
OBJS=""; CNT=0
for s in $SRCS; do
  case "$s" in
    gen/$GROUP/*) o="$C/covobj/${s%.c}.o"; mkdir -p "$(dirname "$o")"
       if [ ! -f "$o" ] || [ "$P/$s" -nt "$o" ]; then echo "$s $o"; fi >> "$C/todo.$$"
       OBJS="$OBJS $o"; CNT=$((CNT+1));;
    *) OBJS="$OBJS $B/obj/${s%.c}.o";;
  esac
done
if [ -f "$C/todo.$$" ]; then
  xargs -P "$JOBS" -n 2 sh -c "cc $CF $PF -c \"$P/\$0\" -o \"\$1\"" < "$C/todo.$$"; rm -f "$C/todo.$$"
fi
VAL="$B/obj/rt/pp_fallback_rom.o $B/obj/rt/mipsi.o $B/obj/hand/hand_adapters.o $B/host/race/race.o $B/host/core/core.o $B/host/core/test/rdram_mirror.o $B/host/core/os_shim.o"
cc $CF -c "$D/covtool.c" -o "$C/covtool.o"
cc $PF -o "$C/covtool" $OBJS $VAL "$C/covtool.o" -lz -lm
cc $PF -o "$C/oracle_cov" $OBJS $VAL "$B/obj/rt/oracle.o" -lz -lm
echo "$OBJS" | tr ' ' '\n' | grep "covobj" > "$C/covobjs.txt"
echo "built $C/covtool + $C/oracle_cov ($CNT instrumented $GROUP objects)"
