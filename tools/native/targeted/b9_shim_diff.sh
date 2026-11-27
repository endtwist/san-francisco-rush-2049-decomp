#!/bin/sh
# tools/native/targeted/b9_shim_diff.sh -- build and run b9_shim_diff.c (see there).
#
#   tools/native/targeted/b9_shim_diff.sh REF_GAME_TREE [BUILD_DIR]
#
# REF_GAME_TREE   the unconverted game/ (for example `git archive native/base game`, extracted)
# The native files are taken from this checkout's game/ (the registry thunks: tools/native/harness/shims/gen).
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
REF=$1
B=${2:-${TMPDIR:-/tmp}/b9-shim-diff}
mkdir -p "$B"
CC=${CC:-cc}
FL="-O2 -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w"
OBJS=""
ren() { echo "-Dpp_$1=$2_$1 -Dpp_thunk_$1=$2_thunk_$1 -Dpp_info_$1=$2_info_$1"; }
while read name path; do
  # reference: the unconverted file of the reference tree; native: the converted file of this checkout
  $CC $FL -I "$REF/runtime" -I "$REF/core" -I "$REF" $(ren "$name" ref) -c "$REF/$path" -o "$B/ref_$name.o"
  case "$path" in runtime/shims/gen/*) nat="$ROOT/tools/native/harness/shims/gen/${path#runtime/shims/gen/}" ;; *) nat="$ROOT/game/$path" ;; esac   # the registry thunks live in the harness
  $CC $FL -I "$ROOT/game/runtime" -I "$ROOT/game/core" -I "$ROOT/game" -I "$ROOT/tools/native/harness" -I "$ROOT/game/runtime/shims" $(ren "$name" nat) $(for d in guMtxIdentF guMtxF2L; do ren $d nat; done) -c "$nat" -o "$B/nat_$name.o"
  OBJS="$OBJS $B/ref_$name.o $B/nat_$name.o"
done <<EOF
strlen runtime/shims/gen/strlen.c
strcat libc/strcat.c
memchr runtime/shims/gen/memchr.c
memcpy runtime/shims/gen/memcpy.c
memset runtime/shims/gen/memset.c
modff runtime/shims/gen/modff.c
guMtxF2L runtime/shims/gen/guMtxF2L.c
guMtxIdentF runtime/shims/gen/guMtxIdentF.c
guMtxIdent runtime/shims/gen/guMtxIdent.c
guOrtho runtime/shims/gen/guOrtho.c
guPerspective runtime/shims/gen/guPerspective.c
osSetEventMesg runtime/shims/gen/osSetEventMesg.c
vec3_length math/vec3_length.c
osGetThreadId runtime/shims/gen/osGetThreadId.c
osScAddClient runtime/shims/gen/osScAddClient.c
update_viewport runtime/shims/gen/update_viewport.c
res_models_mirror_apply memory/res_models_mirror_apply.c
EOF
$CC $FL -I "$ROOT/game/runtime" -I "$ROOT/game/core" -I "$ROOT/game" -c "$HERE/b9_shim_diff.c" -o "$B/test.o"
$CC $FL -I "$ROOT/game/runtime" -I "$ROOT/game/core" -I "$ROOT/game" -c "$ROOT/game/native/native_layout.c" -o "$B/native_layout.o"
$CC $FL -I "$ROOT/game/runtime" -I "$ROOT/game/core" -I "$ROOT/game" -c "$ROOT/game/native/native_ser.c" -o "$B/native_ser.o"
printf '#include "pp_rt.h"\nconst PPPortInfo *const pp_registry[] = { 0 };\nconst int pp_registry_count = 0;\n' > "$B/glue.c"
$CC $FL -I "$ROOT/game/runtime" -I "$ROOT/game/core" -I "$ROOT/game" -c "$B/glue.c" -o "$B/glue.o"
$CC $FL -I "$ROOT/game/runtime" -I "$ROOT/game/core" -I "$ROOT/game" -c "$ROOT/game/runtime/pp_registry.c" -o "$B/pp_registry.o"
$CC $FL -I "$ROOT/game/runtime" -I "$ROOT/game/core" -I "$ROOT/game" -c "$ROOT/game/core/core.c" -o "$B/core.o"
$CC $FL -I "$ROOT/game/runtime" -I "$ROOT/game/core" -I "$ROOT/game" -c "$ROOT/game/core/test/rdram_mirror.c" -o "$B/rdram_mirror.o"
$CC -o "$B/b9_shim_diff" "$B/test.o" $OBJS "$B/native_layout.o" "$B/native_ser.o" "$ROOT/tools/native/callbacks_stub.c" -I "$ROOT/game" -I "$ROOT/game/runtime" -I "$ROOT/game/core" "$B/glue.o" "$B/pp_registry.o" "$B/core.o" "$B/rdram_mirror.o" -lz -lm -lpthread
"$B/b9_shim_diff"
