#!/bin/sh
# tools/audio/boot/build.sh — build bootaudio (the decompiled boot + the audio RSP stage through the
# high-level mixer, docs/063 sec. 11) into $GC_BUILD_DIR/audio-boot/bootaudio.
set -eu
H=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$H/../../.." && pwd)
GC=$ROOT/gamecore
GCB=${GC_BUILD_DIR:-/tmp/audio-build6}
O=$GCB/audio-boot
mkdir -p "$O"
make -s -C "$GC/ported" lib GC_BUILD_DIR="$GCB" >/dev/null
# BOOT_DIR: an alternative copy of gamecore/boot (experiments for the boot lane, e.g. the AI interrupt
# proposal tools/audio/boot/boot_ai_event.patch); OUT: binary name
BD=${BOOT_DIR:-$GC/boot}
OUTB=${OUT:-bootaudio}
CF="-O2 -g -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w -I$GC/ported/rt -I$GC/ported -I$GC/core -I$BD -I$GC"
# the boot sources exactly as the playable runner links them (tools/playable/run SRCS=, minus run.c)
BOOT=$(grep '^SRCS=' "$ROOT/tools/playable/run" | head -1 | sed 's/^SRCS="//; s/"$//' | tr ' ' '\n' | grep -v 'run\.c$' | sed "s#\$GC/boot#$BD#g; s#\$GC#$GC#g" | tr '\n' ' ')
cc $CF -o "$O/$OUTB" "$H/bootaudio.c" $BOOT \
   "$GC/audio/audio_thread.c" "$GC/audio/audio_out.c" "$GC/audio/mixer.c" "$GC/audio/musyx_adpcm.c" \
   "$GCB/ported/libgamecore_ported.a" "$GC/core/core.c" "$GC/core/os_shim.c" \
   "$GC/physics/helpers.c" "$GC/physics/pa_flag_reset.c" "$GC/physics/pa_input_smooth.c" "$GC/physics/pa_pre_sub.c" \
   "$GC/physics/physics_host.c" -lz -lm -lpthread
echo "built $O/$OUTB"
