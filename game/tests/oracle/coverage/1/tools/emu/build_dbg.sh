#!/bin/sh
# coverage/1/tools/emu/build_dbg.sh — build the function-entry capture emulator (cov1cap: copy of the
# wave-2 agent's w2cap) into /tmp/m64-cov1/dbg with its own copy of the debugger-enabled mupen64plus core.
# Never touches /tmp/m64ctl. One instance at a time (run_dbg.sh).
GC_TREE=$(cd "$(dirname "$0")/../../../../../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -e
H=$(cd "$(dirname "$0")" && pwd); O=/tmp/m64-cov1/dbg
mkdir -p $O/cfg $O/cap
CORE_SRC=${COV1_DBG_CORE:-/tmp/m64-w2-musyx/libmupen64plus.dylib}
[ -f $O/libmupen64plus.dylib ] || cp "$CORE_SRC" $O/libmupen64plus.dylib
I="-I/opt/homebrew/include/mupen64plus"
cc -O2 -dynamiclib $I -o $O/w2input.dylib "$H/cov1input.c"
cc -O2 -dynamiclib $I -o $O/w2nullvideo.dylib "$H/cov1nullvideo.c"
cc -O2 $I -o $O/cov1cap "$H/cov1cap.c" -lz
if [ ! -f $O/cfg/mupen64plus.cfg ]; then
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
echo "built $O/cov1cap"
