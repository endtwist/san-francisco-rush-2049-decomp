#!/bin/sh
# tools/audio/native/prove.sh [FRAMES] — headless proof (docs/063 sec. 8): menu music rendered by the
# DECOMPILED MusyX engine + the high-level mixer, from a real RDRAM state, against the emulator.
#
#   1. build tools/audio/native (production library + the musyx batch ports it lacks);
#   2. run it from dumps/musyx/rec/menuwav/rdram_f02400.bin.gz (main menu, song 6; recorded by
#      tools/audio/rec/run.sh menuwav with M64DUMPS) for FRAMES VI frames (default 4500 = 75 s);
#   3. SFD gate: every voice block the engine built == the emulator's block for the same
#      subframe (tasks_4860.bin.gz = the emulator's recorded tasks 4860.., pre-RSP chunks;
#      compare_sfd.py: bytes the mixer reads; unwritten stale fields masked);
#   4. audio gate: native48.wav (the app path: audio_out ring, 48 kHz sinc) against the
#      emulator's recorded RSP output for the same tasks, docs/063 sec. 4 tolerances
#      (tools/audio/rec/metrics.py + check.py); N64-rate SNR of native22.wav (cubic) reported.
# Exit 0 only if both gates pass. Needs python3.13 + numpy for the audio metrics.
set -eu
H=$(cd "$(dirname "$0")" && pwd)
R=$(cd "$H/../../.." && pwd)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/gamecore-build}
B=$GCB/audio-native/prove
PY=${PY:-/opt/homebrew/bin/python3.13}
F=${1:-4500}
A=$R/dumps/musyx/rec/menuwav
ROM=${RUSH_ROM:-"$R/San Francisco Rush 2049 (USA).z64"}
[ -f "$A/rdram_f02400.bin.gz" ] && [ -f "$A/tasks_4860.bin.gz" ] || { echo "SKIP: $A missing"; exit 0; }
[ -f "$ROM" ] || { echo "SKIP: ROM image missing ($ROM): the engine streams samples from it"; exit 0; }
mkdir -p "$B"
sh "$H/build.sh"
gunzip -c "$A/rdram_f02400.bin.gz" > "$B/dump.bin"
[ -f "$B/tasks.bin" ] || gunzip -c "$A/tasks_4860.bin.gz" > "$B/tasks.bin"
"$GCB/audio-native/native" "$B/dump.bin" "$F" "$B" "$ROM" 2> "$B/native.log" || { tail "$B/native.log"; exit 1; }
grep '^native' "$B/native.log"
grep -c '^  STUB' "$B/native.log" | awk '{print "stubs hit: " $1}'
echo "== SFD gate: decompiled engine vs emulator, every subframe =="
set +e
python3 "$H/compare_sfd.py" "$B" "$B/tasks.bin" | tee "$B/sfd.txt"
SFD=$?
set -e
AL=$(grep '^ALIGN' "$B/sfd.txt" || true)
[ -n "$AL" ] || { echo "FAIL: no alignment"; exit 1; }
FIRST=$(echo "$AL" | awk '{print $2}'); CNT=$(echo "$AL" | awk '{print $3}')
cc -std=c11 -O2 -o "$B/mixval" "$R/tools/audio/rec/mixval.c" "$R/gamecore/audio/mixer.c" "$R/gamecore/audio/musyx_adpcm.c" -lm
MIX_WAV_REF="$B/ref22.wav" "$B/mixval" "$B/tasks.bin" 0 1 "$FIRST" "$CNT" | sed 's/^/mixer on the recorded SFDs: /'
echo "== N64 rate: native22.wav vs the emulator's RSP output =="
$PY "$H/snr.py" "$B/native22.wav" "$B/ref22.wav"
echo "== 48 kHz: native48.wav (audio_out ring) vs the emulator's RSP output, docs/063 sec. 4 =="
echo "native_menu_song06 $($PY "$R/tools/audio/rec/metrics.py" "$B/native48.wav" "$B/ref22.wav" --json 2>/dev/null)" > "$B/metrics.txt"
set +e
$PY "$R/tools/audio/rec/check.py" "$B/metrics.txt"
CHK=$?
set -e
if [ $SFD = 0 ] && [ $CHK = 0 ]; then echo "native audio proof: PASS"; exit 0; fi
echo "native audio proof: FAIL (sfd $SFD, audio $CHK)"; exit 1
