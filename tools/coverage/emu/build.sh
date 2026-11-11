#!/bin/bash
# cov10 private emulator (docs/079): a COPY of harness/m64core-dbg with the call counter
# (covhook.c via patch_core.py), the scripted frontend m64cov and the covinput plugin.
# Everything lands in $M64COV_DIR (default /tmp/m64-cov10). Needs: harness/m64core-dbg
# (gitignored, local only), Homebrew mupen64plus 2.6.0 headers/plugins.
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
D="${M64COV_DIR:-/tmp/m64-cov10}"
INC=/opt/homebrew/Cellar/mupen64plus/2.6.0/include
[ -d "$INC" ] || INC=/opt/homebrew/include
if [ ! -d "$ROOT/harness/m64core-dbg" ]; then echo "SKIP: harness/m64core-dbg missing (local-only emulator tree)"; exit 2; fi
mkdir -p "$D"/{cfg,save,runs}
if [ ! -f "$D/core/projects/unix/libmupen64plus.dylib" ] || ! nm -gU "$D/core/projects/unix/libmupen64plus.dylib" | grep -q _cov_dump; then
  rm -rf "$D/core"; cp -R "$ROOT/harness/m64core-dbg" "$D/core"
  python3 "$HERE/patch_core.py" "$D/core"
  (cd "$D/core/projects/unix" && make clean >/dev/null 2>&1 || true; make all -j4 > "$D/core-build.log" 2>&1)
fi
clang -O2 -I"$INC" -o "$D/m64cov" "$HERE/m64cov.c"
clang -O2 -shared -I"$INC" -o "$D/covinput.dylib" "$HERE/covinput.c"
clang -O2 -shared -I"$INC" -o "$D/m64nullvideo.dylib" "$ROOT/harness/m64ctl/m64nullvideo.c"
cat > "$D/cfg/mupen64plus.cfg" <<CFG
[Core]
Version = 1.010000
OnScreenDisplay = False
R4300Emulator = 1
NoCompiledJump = False
DisableExtraMem = False
EnableDebugger = False
CountPerOp = 0
SaveStatePath = "$D/save"
ScreenshotPath = "$D/save"
SaveSRAMPath = "$D/save"
SharedDataPath = "$D/save"
CFG
echo "built $D"
