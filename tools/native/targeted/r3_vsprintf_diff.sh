#!/bin/sh
# tools/native/targeted/r3_vsprintf_diff.sh -- build and run r3_vsprintf_diff.c (see there).
#
#   tools/native/targeted/r3_vsprintf_diff.sh REF_GAME_TREE [BUILD_DIR]
#
# REF_GAME_TREE   the unconverted game/ (for example `git archive native/base game`, extracted)
# The native files are taken from this checkout's game/ (the registry thunks: tools/native/harness/shims/gen).
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
REF=$1
B=${2:-${TMPDIR:-/tmp}/r3-vsprintf-diff}
mkdir -p "$B"
CC=${CC:-cc}
FL="-O2 -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w"
INC="-I $ROOT/game/runtime -I $ROOT/game/core -I $ROOT/game -I $ROOT/tools/native/harness -I $ROOT/game/runtime/shims"
ren() { echo "-Dpp_$1=$2_$1 -Dpp_thunk_$1=$2_thunk_$1 -Dpp_info_$1=$2_info_$1"; }
R=""
N=""
for n in vsprintf modf __ecvt_internal __round_helper; do
  R="$R $(ren $n ref)"
  N="$N $(ren $n nat)"
done
$CC $FL -I "$REF/runtime" -I "$REF/core" -I "$REF" $R -c "$REF/runtime/shims/gen/vsprintf.c" -o "$B/ref_vsprintf.o"
$CC $FL $INC $N -c "$ROOT/tools/native/harness/shims/gen/vsprintf.c" -o "$B/nat_vsprintf.o"
for f in memcpy strlen memchr; do $CC $FL $INC -c "$ROOT/tools/native/harness/shims/gen/$f.c" -o "$B/$f.o"; done
$CC $FL $INC -c "$HERE/r3_vsprintf_diff.c" -o "$B/test.o"
$CC $FL $INC -c "$ROOT/game/native/native_layout.c" -o "$B/native_layout.o"
$CC $FL $INC -c "$ROOT/game/native/native_ser.c" -o "$B/native_ser.o"
printf '#include "pp_rt.h"\nconst PPPortInfo *const pp_registry[] = { 0 };\nconst int pp_registry_count = 0;\n' > "$B/glue.c"
$CC $FL $INC -c "$B/glue.c" -o "$B/glue.o"
$CC $FL $INC -c "$ROOT/game/runtime/pp_registry.c" -o "$B/pp_registry.o"
$CC $FL $INC -c "$ROOT/game/core/core.c" -o "$B/core.o"
$CC $FL $INC -c "$ROOT/game/core/test/rdram_mirror.c" -o "$B/rdram_mirror.o"
$CC -o "$B/r3_vsprintf_diff" "$B/test.o" "$B/ref_vsprintf.o" "$B/nat_vsprintf.o" "$B/memcpy.o" "$B/strlen.o" "$B/memchr.o" "$B/native_layout.o" "$B/native_ser.o" "$ROOT/tools/native/callbacks_stub.c" -I "$ROOT/game" -I "$ROOT/game/runtime" -I "$ROOT/game/core" "$B/glue.o" "$B/pp_registry.o" "$B/core.o" "$B/rdram_mirror.o" -lz -lm -lpthread
"$B/r3_vsprintf_diff"
