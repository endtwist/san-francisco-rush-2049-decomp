#!/bin/sh
# tools/audio/rec/build.sh — build the audio recording emulator into /tmp/m64-audio2
# (own copy; never touches /tmp/m64ctl or other lanes' dirs). Homebrew mupen64plus 2.6.0.
set -e
H=$(cd "$(dirname "$0")" && pwd)
O=${M64REC_BIN:-/tmp/m64-audio2}
mkdir -p "$O/cfg"
I="-I/opt/homebrew/include/mupen64plus -I/opt/homebrew/include"
for p in recvideo recinput rsprec recaudio; do cc -O2 -dynamiclib $I -o "$O/$p.dylib" "$H/$p.c"; done
cc -O2 $I -o "$O/m64rec" "$H/m64rec.c"
if [ ! -f "$O/cfg/mupen64plus.cfg" ]; then
cat > "$O/cfg/mupen64plus.cfg" <<CFG
[Core]
Version = 1.010000
OnScreenDisplay = False
R4300Emulator = 2
EmulateClear = True
DisableExtraMem = False
SaveStatePath = "$O"
ScreenshotPath = "$O/shots"
SaveSRAMPath = "$O"
SharedDataPath = "$O"
CFG
fi
mkdir -p "$O/shots"
echo "built $O"
