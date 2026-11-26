#!/bin/sh
# tools/audio/native/prove.sh [SESSION...] -- headless audio proof of the native engine: every audio task of a session played by the native
# build (this tree) against the same session played by the reference build (REF, default c6757b7a: the original port).
#
#   1. builds the playable runner of this tree and of the reference tree (git archive REF into the build folder; its runner gets the audio
#      tap of this tree: tools/audio/native/audio_tap.h, hooked on its audio task start; the reference's game code is not touched);
#   2. plays each session (tools/refactor/gram.py sessions: the modes, playthru and pak scripts; default menu_audio race attract title_menu)
#      on both with RUN_AUDIO_TAP: the task files hold every audio task's SFD blocks and the sample bytes its voices name;
#   3. SFD gate: compare_taps.py pairs the tasks by number and compares every SFD block on the bytes the mixer reads (compare_sfd.live) and
#      the sample bytes; both runs must make the same tasks;
#   4. mixer output: tapmix renders both task files with the game's mixer (22047 Hz, cubic); snr.py reports SNR / correlation of the native
#      WAV against the reference WAV (python3.13 + numpy; skipped without them).
# Exit 0 only if every session's tasks are identical. Build folder: $GC_BUILD_DIR/audio-prove (default /tmp/audio-prove); PROVE_NATIVE_BUILD and
# PROVE_OUT name the native build folder and the output folder (another tree, e.g. a base, with the same reference build).
set -eu
H=$(cd "$(dirname "$0")" && pwd)
R=$(cd "$H/../../.." && pwd)
REF=${REF:-c6757b7a}
B=${GC_BUILD_DIR:-/tmp}/audio-prove
PY=${PY:-/opt/homebrew/bin/python3.13}
RES=${RUSH_RESOURCES:-/Users/joshuagross/Source/rush-2149-rebuild/Rush2049-Mac/Resources}
SESSIONS=${*:-menu_audio race attract title_menu}
NB=${PROVE_NATIVE_BUILD:-$B/native}   # the native build folder (one per tree)
OUT=${PROVE_OUT:-$B/out}
mkdir -p "$B/ref" "$OUT"

# 1. the runners
NBIN=$(GC_BUILD_DIR="$NB" "$R/tools/playable/run" --build-only)
if [ ! -x "$B/ref/build/playable/run_bin" ] || [ "$(cat "$B/ref/rev" 2>/dev/null)" != "$REF" ]; then
  rm -rf "$B/ref/tree"; mkdir -p "$B/ref/tree"
  git -C "$R" archive "$REF" game tools Rush2049-Mac/Sources | tar -x -C "$B/ref/tree"
  python3 - "$B/ref/tree/tools/playable/run.c" "$H/audio_tap.h" <<'EOF'
import sys
p, tap = sys.argv[1], sys.argv[2]
s = open(p).read()
old = 'static void on_sp(void *user, u32 task, u32 type) { (void)user; (void)task; if (type == 1) g_gfx_seen++; }'
assert old in s, 'reference run.c: on_sp not found'
new = '''#include "%s"
/* the audio tap (tools/audio/native/prove.sh): the reference's audio task, its SFD blocks and sample bytes read from the memory image */
static void tap_read(u32 phys, u8 *dst, u32 n) { memcpy(dst, gc_rdram + (phys & 0x7FFFFF), n); }
static void on_sp(void *user, u32 task, u32 type)
{
    (void)user;
    if (type == 1) g_gfx_seen++;
    if (type == 2 && audio_tap_open()) {
        u32 data = pp_ld_u32(task + 0x30), n = pp_ld_u32(task + 0x34);
        if (n > 8) n = 8;
        audio_tap_task(boot_os_field(), data, n, gc_rdram + (data & 0x7FFFFF), tap_read);
    }
}''' % tap
open(p, 'w').write(s.replace(old, new))
EOF
  echo "$REF" > "$B/ref/rev"
fi
RBIN=$(GC_BUILD_DIR="$B/ref/build" "$B/ref/tree/tools/playable/run" --build-only)
cc -std=gnu11 -O2 -w -I "$R/game/runtime" -I "$R/game/core" -I "$R/game" -o "$B/tapmix" "$H/tapmix.c" "$R/game/audio/mixer.c" "$R/game/audio/musyx_adpcm.c" -lm

# 2..4 per session
FAIL=0
for name in $SESSIONS; do
  ARGS=$(python3 -c "
import sys; sys.path.insert(0, '$R/tools/refactor'); import gram, shlex
for k, n, a in gram.sessions(['modes', 'playthru', 'pak']):
    if n == '$name': print(' '.join(shlex.quote(x) for x in a)); break
")
  [ -n "$ARGS" ] || { echo "$name: no such session"; FAIL=1; continue; }
  RARGS=$(echo "$ARGS" | sed "s#$R#$B/ref/tree#g")
  eval "set -- $ARGS"
  RUN_AUDIO_TAP="$OUT/$name.native.bin" PP_STUB_QUIET=1 "$NBIN" --resources "$RES" --other "$R/tools/playable/other_lanes.txt" "$@" --timeout 3000 > "$OUT/$name.native.log" 2>&1 || true
  eval "set -- $RARGS"
  RUN_AUDIO_TAP="$OUT/$name.ref.bin" PP_STUB_QUIET=1 "$RBIN" --resources "$RES" --other "$B/ref/tree/tools/playable/other_lanes.txt" "$@" --timeout 3000 > "$OUT/$name.ref.log" 2>&1 || true
  grep -h '^\(SUMMARY\|DIED\|TIMEOUT\)' "$OUT/$name.native.log" "$OUT/$name.ref.log" | sed 's/^/  /' || true
  python3 "$H/compare_taps.py" "$OUT/$name.native.bin" "$OUT/$name.ref.bin" "$name" || FAIL=1
  "$B/tapmix" "$OUT/$name.native.bin" "$OUT/$name.native.wav" | sed 's/^/  /'
  "$B/tapmix" "$OUT/$name.ref.bin" "$OUT/$name.ref.wav" | sed 's/^/  /'
  if [ -x "$PY" ] && "$PY" -c 'import numpy' 2>/dev/null; then
    "$PY" "$H/snr.py" "$OUT/$name.native.wav" "$OUT/$name.ref.wav" | sed 's/^/  mixer output, native vs reference: /'
  fi
done
if [ $FAIL = 0 ]; then echo "native audio proof: PASS"; exit 0; fi
echo "native audio proof: FAIL"; exit 1
