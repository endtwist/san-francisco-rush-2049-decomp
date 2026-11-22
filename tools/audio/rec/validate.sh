#!/bin/sh
# tools/audio/rec/validate.sh — validate game/audio/mixer.c against emulator recordings
#. Needs the sessions recorded by run.sh (idle, menus, race; race with
# M64DUMPS=4000) — archived in dumps/musyx/rec/<session>/ (default; $AUDIO_REC overrides,
# e.g. /tmp/m64-audio2/cap for a fresh recording) — and python3.13 with numpy. SKIPs when absent.
#  1. N64-rate check: every recorded SFD rendered (cubic) vs the block the reference RSP wrote.
#  2. 48 kHz (sinc) renders vs reference: menu song (song 6), race mix (song 0 + engine + SFX),
#     engine alone at idle / mid / high RPM, single SFX — isolated references made by
#     replaying the same tasks through the reference HLE with only those voices (hleref).
# Thresholds (fail = exit 1) are in check.py.
set -e
H=$(cd "$(dirname "$0")" && pwd)
R=$(cd "$H/../../.." && pwd)
B=${GC_BUILD_DIR:-/tmp/audio2-build}/rec
C=${AUDIO_REC:-$R/dumps/musyx/rec}
PY=${PY:-/opt/homebrew/bin/python3.13}
mkdir -p "$B"
for s in idle menus race; do [ -f $C/$s/tasks.bin ] || { echo "SKIP: $C/$s/tasks.bin missing (tools/audio/rec/run.sh)"; exit 0; }; done
DUMP=$C/race/rdram_f04000.bin
[ -f "$DUMP" ] || { echo "SKIP: $DUMP missing"; exit 0; }
cc -std=gnu11 -O2 -I"$R/game" -I"$R/game/core" -I"$R/game/runtime" -o "$B/mixval" "$H/mixval.c" "$R/game/audio/mixer.c" "$R/game/audio/musyx_adpcm.c" -lm
cc -O2 -I/opt/homebrew/include/mupen64plus -o "$B/hleref" "$H/hleref.c"
OUT=$B/results.txt; : > "$OUT"
echo "== N64-rate, every recorded SFD (cubic, effects on): gate SNR >= 24 dB, subframe corr p10 >= 0.99 ==" | tee -a "$OUT"
N64FAIL=0
for s in idle menus race; do
  line=$("$B/mixval" $C/$s/tasks.bin 0 1)
  printf '%-6s %s\n' $s "$line" | tee -a "$OUT"
  echo "$line" | awk '{for(i=1;i<=NF;i++){if($i=="SNR")snr=$(i+1); if($i=="p10")p=$(i+1)}} END{exit !(snr>=24 && p>=0.99)}' || { echo "  FAIL $s"; N64FAIL=1; }
done
# case NAME SESSION FIRST COUNT [MIX_TBL]
case_() {
  n=$1; s=$2; f=$3; c=$4; t=$5
  if [ -n "$t" ]; then
    MIX_TBL=$t "$B/hleref" $C/$s/tasks.bin "$DUMP" "$B/$n.ref.wav" $f $c 2>/dev/null
    MIX_TBL=$t MIX_RATE=48000 MIX_WAV_HI="$B/$n.hi.wav" "$B/mixval" $C/$s/tasks.bin 0 1 $f $c > /dev/null
  else
    MIX_RATE=48000 MIX_WAV_HI="$B/$n.hi.wav" MIX_WAV_REF="$B/$n.ref.wav" "$B/mixval" $C/$s/tasks.bin 0 1 $f $c > /dev/null
  fi
  echo "$n $($PY "$H/metrics.py" "$B/$n.hi.wav" "$B/$n.ref.wav" --json)" >> "$B/metrics.txt"
}
: > "$B/metrics.txt"
case_ song06_menu   idle  1000 1400
case_ song00_race   race  5000 4100
case_ engine_idle   race  5200 300  0x1af8a0,0x1afaa0
case_ engine_revdown race 5600 400  0x1af8a0,0x1afaa0
case_ engine_high   race  6300 450  0x1af8a0,0x1afaa0
case_ engine_cruise race  8300 800  0x1af8a0,0x1afaa0
case_ sfx_s164      race  4800 1600 0x1afba0
case_ sfx_s262      race  6757 1260 0x1b0da0
case_ sfx_s269      race  7131 1380 0x1b11a0
case_ sfx_menu_s255 menus 4742 3530 0x1af5a0
case_ sfx_menu_s254 menus 3968 3530 0x1af4a0
set +e
$PY "$H/check.py" "$B/metrics.txt" | tee -a "$OUT"
CF=$(tail -1 "$OUT" | awk '{split($1,a,"/"); print (a[1]==a[2])?0:1}')
[ $N64FAIL = 0 ] && [ "$CF" = 0 ] && { echo "mixer validation: PASS"; exit 0; }
echo "mixer validation: FAIL"; exit 1
