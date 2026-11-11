#!/bin/bash
# tools/sbs/emu/build.sh — the sbs private emulator (docs/081). DEVELOPMENT ONLY.
# A COPY of harness/m64core-dbg + tools/sbs/emu/sbshook.c (patch_sbs.py: jump hook for the
# game_loop alignment, store hook for write watches), the frontend m64sbs, the sbsinput plugin
# and the null video plugin. Everything lands in $SBS_DIR (default /tmp/m64-sbs); harness/ is
# never touched. exit 2 = SKIP (no harness/m64core-dbg).
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
D="${SBS_DIR:-/tmp/m64-sbs}"
INC=/opt/homebrew/Cellar/mupen64plus/2.6.0/include
[ -d "$INC" ] || INC=/opt/homebrew/include
if [ ! -d "$ROOT/harness/m64core-dbg" ]; then echo "SKIP: harness/m64core-dbg missing (local-only emulator tree)"; exit 2; fi
mkdir -p "$D"/{cfg,save}
LIB="$D/core/projects/unix/libmupen64plus.dylib"
STAMP=$(cat "$HERE/sbshook.c" "$HERE/patch_sbs.py" | cksum | awk '{print $1}')
if [ ! -f "$LIB" ] || [ "$(cat "$D/core.stamp" 2>/dev/null)" != "$STAMP" ]; then
  rm -rf "$D/core"; cp -R "$ROOT/harness/m64core-dbg" "$D/core"
  python3 "$HERE/patch_sbs.py" "$D/core"
  (cd "$D/core/projects/unix" && { make clean >/dev/null 2>&1 || true; } && make all -j4 > "$D/core-build.log" 2>&1) \
    || { tail -20 "$D/core-build.log"; echo "FAIL: core build ($D/core-build.log)"; exit 1; }
  echo "$STAMP" > "$D/core.stamp"
fi
clang -O2 -I"$INC" -o "$D/m64sbs" "$HERE/m64sbs.c"
clang -O2 -shared -I"$INC" -o "$D/sbsinput.dylib" "$HERE/sbsinput.c"
clang -O2 -shared -I"$INC" -o "$D/m64nullvideo.dylib" "$ROOT/harness/m64ctl/m64nullvideo.c"
# cached interpreter (the hooks live in the interpreters); RandomizeInterrupt = False: the core's
# default randomizes PI/SI interrupt timing from srand(time()) — the one nondeterminism of a run
cat > "$D/cfg/mupen64plus.cfg" <<CFG
[Core]
Version = 1.010000
OnScreenDisplay = False
R4300Emulator = 1
NoCompiledJump = False
DisableExtraMem = False
EnableDebugger = False
CountPerOp = 0
RandomizeInterrupt = False
SaveStatePath = "$D/save"
ScreenshotPath = "$D/save"
SaveSRAMPath = "$D/save"
SharedDataPath = "$D/save"
CFG
echo "built $D"
