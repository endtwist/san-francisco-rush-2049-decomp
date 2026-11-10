#!/bin/sh
# tools/audio/native/build.sh — build the headless native audio driver (native.c) into
# $GC_BUILD_DIR/audio-native/native: production library (gamecore/ported make lib) + the musyx
# batch ports it lacks (gen_table.py) + gamecore/audio (audio thread drivers, mixer, bridge).
set -eu
H=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$H/../../.." && pwd)
GC=$ROOT/gamecore
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/gamecore-build}
O=$GCB/audio-native
mkdir -p "$O/obj"
make -s -C "$GC/ported" lib GC_BUILD_DIR="$GCB" >/dev/null
LIB=$GCB/ported/libgamecore_ported.a
CF="-O2 -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w -I$GC/ported/rt -I$GC/core -I$GC"
EXTRA=$(python3 "$H/gen_table.py" "$O/table.c" "$LIB")
OBJS=""
for f in $EXTRA; do
  o="$O/obj/$(basename "$(dirname "$f")")_$(basename "$f" .c).o"
  [ "$o" -nt "$f" ] || cc $CF -c "$f" -o "$o"
  OBJS="$OBJS $o"
done
cc $CF -o "$O/native" "$H/native.c" "$O/table.c" $OBJS \
   "$GC/audio/audio_thread.c" "$GC/audio/audio_out.c" "$GC/audio/mixer.c" "$GC/audio/musyx_adpcm.c" \
   "$LIB" "$GC/core/core.c" "$GC/core/os_shim.c" "$GC/physics/helpers.c" \
   "$GC/physics/pa_flag_reset.c" "$GC/physics/pa_input_smooth.c" "$GC/physics/pa_pre_sub.c" "$GC/physics/physics_host.c" -lz -lm
echo "built $O/native ($(echo $EXTRA | wc -w | tr -d ' ') musyx batch ports outside production)"
