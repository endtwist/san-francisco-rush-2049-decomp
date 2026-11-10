#!/bin/sh
# tools/port2/musyx/emu/build.sh — build the wave-2 musyx capture emulator into /tmp/m64-w2-musyx
# (own copy of the debugger-enabled mupen64plus core + config; never touches /tmp/m64ctl).
set -e
H=$(cd "$(dirname "$0")" && pwd)
O=${W2_HOME:-/tmp/m64-w2-musyx}
mkdir -p $O/cfg $O/cap
CORE_SRC=${W2_DBG_CORE:-/tmp/m64core-dbg/projects/unix/libmupen64plus.dylib}
[ -f $O/libmupen64plus.dylib ] || cp "$CORE_SRC" $O/libmupen64plus.dylib
I="-I/opt/homebrew/include/mupen64plus"
cc -O2 -dynamiclib $I -o $O/w2input.dylib "$H/w2input.c"
cc -O2 -dynamiclib $I -o $O/w2nullvideo.dylib "$H/w2nullvideo.c"
cc -O2 $I -o $O/w2cap "$H/w2cap.c" -lz
if [ ! -f $O/cfg/mupen64plus.cfg ]; then
  # pure interpreter (the debugger hooks every instruction there), debugger on, all paths in $O
  cat > $O/cfg/mupen64plus.cfg <<CFG
[Core]
Version = 1.010000
OnScreenDisplay = False
R4300Emulator = 0
EmulateClear = True
DisableExtraMem = False
SaveStatePath = "$O"
ScreenshotPath = "$O"
CurrentStateSlot = 0
NoCompiledJump = False
CountPerOp = 0
CountPerOpDenomPot = 0
AutoStateSlotIncrement = False
EnableDebugger = True
SaveSRAMPath = "$O"
SharedDataPath = "$O"
CFG
fi
echo "built $O"
