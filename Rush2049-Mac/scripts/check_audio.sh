#!/bin/sh
# Rush2049-Mac/scripts/check_audio.sh — menu music in the app vs the native audio proof
# and the emulator ( P5). Needs Resources/data, python3.13 + numpy.
#   1. tools/audio/native/prove.sh 2400 (the audio lane's proof: decompiled engine vs emulator)
#   2. the app itself (GUI, CoreAudio), 45 s on the menus with RUSH_AUDIO_REC, trimmed to 40 s from
#      its first frame -> tools/audio/rec metrics/check against the emulator's RSP output
set -eu
APP=$(cd "$(dirname "$0")/.." && pwd); R=$(cd "$APP/.." && pwd)
GCB=${GC_BUILD_DIR:-/tmp/app-build}; PY=${PY:-/opt/homebrew/bin/python3.13}
P=$GCB/audio-native/prove
GC_BUILD_DIR=$GCB sh "$R/tools/audio/native/prove.sh" 2400 | tail -3
cd "$APP"
RUSH_QUIT_AFTER=45 RUSH_AUDIO_REC=$GCB/app_menu_live.wav .build/debug/Rush2049 2>&1 | grep 'recorded' || true
$PY "$APP/scripts/trim_live.py" "$GCB/app_menu_live.wav" "$GCB/app_menu_live_trim.wav"
echo "app_menu_live $($PY "$R/tools/audio/rec/metrics.py" "$GCB/app_menu_live_trim.wav" "$P/ref22.wav" --json 2>/dev/null)" > "$GCB/app_live_metrics.txt"
$PY "$R/tools/audio/rec/check.py" "$GCB/app_live_metrics.txt"
