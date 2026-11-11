#!/bin/sh
# Rush2049-Mac/scripts/check_audio.sh — menu music in the app vs the native audio proof
# and the emulator (docs/061 P5). Needs Resources/data, python3.13 + numpy.
# NOTE (docs/075): the app's menu state is now the game's own main menu (power-on boot to
# field 410), no longer the snapshot rdram_f02400 the native proof starts from, so step 2's
# byte identity needs a native proof from the same state (audio lane); step 3 is unaffected.
#   1. tools/audio/native/prove.sh 2400 (the audio lane's proof: decompiled engine vs emulator)
#   2. RUSH_SELFTEST=audio: the app's own path, headless, 2400 VI frames -> must be byte-identical
#      to the proof's native48.wav
#   3. the app itself (GUI, CoreAudio), 45 s on the menus with RUSH_AUDIO_REC, trimmed to 40 s from
#      its first frame -> tools/audio/rec metrics/check against the emulator's RSP output
set -eu
APP=$(cd "$(dirname "$0")/.." && pwd); R=$(cd "$APP/.." && pwd)
GCB=${GC_BUILD_DIR:-/tmp/app-build}; PY=${PY:-/opt/homebrew/bin/python3.13}
P=$GCB/audio-native/prove
GC_BUILD_DIR=$GCB sh "$R/tools/audio/native/prove.sh" 2400 | tail -3
cd "$APP"
RUSH_AUDIO_REF=$P/native48.wav RUSH_SELFTEST_OUT=$GCB/app_selftest48.wav RUSH_SELFTEST=audio .build/debug/Rush2049 2>/dev/null | grep '^audio'
RUSH_QUIT_AFTER=45 RUSH_AUDIO_REC=$GCB/app_menu_live.wav .build/debug/Rush2049 2>&1 | grep 'recorded' || true
$PY "$APP/scripts/trim_live.py" "$GCB/app_menu_live.wav" "$GCB/app_menu_live_trim.wav"
echo "app_menu_live $($PY "$R/tools/audio/rec/metrics.py" "$GCB/app_menu_live_trim.wav" "$P/ref22.wav" --json 2>/dev/null)" > "$GCB/app_live_metrics.txt"
$PY "$R/tools/audio/rec/check.py" "$GCB/app_live_metrics.txt"
