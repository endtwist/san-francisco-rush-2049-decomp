#!/bin/sh
# coverage/3 build: the standard ported objects (game/runtime/Makefile,
# into a PRIVATE build dir) + oracle3 (oracle.c copy with poke=) + oracle3cov
# (same, with clang source coverage on the ported files of coverage/3's
# subsystems, for executed-line reports) + survey3.
# Never writes the tree outside coverage/3; build outputs go to $COV3_BUILD.
GC_TREE=$(cd "$(dirname "$0")/../../../../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
P=$(cd "$HERE/../../.." && pwd)            # gamecore/ported
GC=$(cd "$P/.." && pwd)
B=${COV3_BUILD:-/tmp/m64-cov3/build/ported}
JOBS=$( (sysctl -n hw.ncpu 2>/dev/null || nproc) | head -1)
make -s -C "$P" -j"$JOBS" BUILD="$B" oracle >/dev/null
CF="-O2 -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w -I$P/rt -I$GC/core -I$GC"
cc $CF -c "$HERE/oracle3.c" -o "$B/obj/oracle3.o"
SRCS=$(make -s -C "$P" list)
PORT=""; for s in $SRCS; do PORT="$PORT $B/obj/${s%.c}.o"; done
REST="$B/obj/rt/pp_fallback_rom.o $B/obj/rt/mipsi.o $B/obj/hand/hand_adapters.o $B/host/race/race.o $B/host/core/core.o $B/host/core/test/rdram_mirror.o $B/host/core/os_shim.o"
cc -o "$B/oracle3" $PORT "$B/obj/oracle3.o" $REST -lz -lm
# coverage build of coverage/3's subsystems
COV3_SUBS="physics frontend objects camera track input inflate effects hud battle"
mkdir -p "$B/cov"
COVPORT=""
for s in $SRCS; do
  sub=$(echo "$s" | cut -d/ -f2)
  case " $COV3_SUBS " in
    *" $sub "*)
      if [ "$(echo "$s" | cut -d/ -f1)" = gen ]; then
        o="$B/cov/${s%.c}.o"; mkdir -p "$(dirname "$o")"
        if [ ! -f "$o" ] || [ "$P/$s" -nt "$o" ]; then
          cc $CF -fprofile-instr-generate -fcoverage-mapping -c "$P/$s" -o "$o" &
        fi
        COVPORT="$COVPORT $o"; continue
      fi;;
  esac
  COVPORT="$COVPORT $B/obj/${s%.c}.o"
done
wait
cc -fprofile-instr-generate -o "$B/oracle3cov" $COVPORT "$B/obj/oracle3.o" $REST -lz -lm
cc -O2 -I"$P/rt" -o "$B/survey" "$HERE/survey3.c" "$P/rt/mipsi.c" -lz -lm
echo "built $B/oracle3 $B/oracle3cov $B/survey"
cc -O2 -I"$P/rt" -o "$B/argpool" "$HERE/argpool.c" "$P/rt/mipsi.c" -lz -lm
echo "built $B/argpool"
