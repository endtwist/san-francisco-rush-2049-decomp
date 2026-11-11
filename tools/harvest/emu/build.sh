#!/bin/bash
# harvest10 private emulator (docs/080). Builds ONE patched core in $HARVEST_EMU (default
# /tmp/m64-harvest10): a COPY of harness/m64core-dbg + the cov10 call counter
# (tools/coverage/emu/patch_core.py) + the entry-capture hook (tools/harvest/emu/patch_cap.py),
# the cov10 frontend m64cov (tools/coverage/emu/m64cov.c, capture-aware) and the input / null
# video plugins. harness/ is never touched. With a shard name, also lays out the shard's own
# emulator directory /tmp/m64-harvest-<SHARD> (copy of the core + plugins, its own cfg/save).
#   build.sh [SHARD]          exit 2 = SKIP (no harness/m64core-dbg)
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
CE="$ROOT/tools/coverage/emu"
D="${HARVEST_EMU:-/tmp/m64-harvest10}"
INC=/opt/homebrew/Cellar/mupen64plus/2.6.0/include
[ -d "$INC" ] || INC=/opt/homebrew/include
if [ ! -d "$ROOT/harness/m64core-dbg" ]; then echo "SKIP: harness/m64core-dbg missing (local-only emulator tree)"; exit 2; fi
mkdir -p "$D"
LIB="$D/core/projects/unix/libmupen64plus.dylib"
# rebuild when the hook sources changed (stamp = their checksum)
STAMP=$(cat "$CE/covhook.c" "$CE/patch_core.py" "$HERE/caphook.c" "$HERE/patch_cap.py" | cksum | awk '{print $1}')
if [ ! -f "$LIB" ] || [ "$(cat "$D/core.stamp" 2>/dev/null)" != "$STAMP" ] || ! nm -gU "$LIB" | grep -q _cap_init; then
  rm -rf "$D/core"; cp -R "$ROOT/harness/m64core-dbg" "$D/core"
  python3 "$CE/patch_core.py" "$D/core"
  python3 "$HERE/patch_cap.py" "$D/core"
  (cd "$D/core/projects/unix" && { make clean >/dev/null 2>&1 || true; } && make all -j4 > "$D/core-build.log" 2>&1) \
    || { tail -20 "$D/core-build.log"; echo "FAIL: core build ($D/core-build.log)"; exit 1; }
  echo "$STAMP" > "$D/core.stamp"
fi
clang -O2 -I"$INC" -o "$D/m64cov" "$CE/m64cov.c"
clang -O2 -shared -I"$INC" -o "$D/covinput.dylib" "$CE/covinput.c"
clang -O2 -shared -I"$INC" -o "$D/m64nullvideo.dylib" "$ROOT/harness/m64ctl/m64nullvideo.c"
cfg() {  # cfg DIR -> DIR/cfg/mupen64plus.cfg (cached interpreter: the hooks are in the interpreters)
  mkdir -p "$1"/{cfg,save}
  cat > "$1/cfg/mupen64plus.cfg" <<CFG
[Core]
Version = 1.010000
OnScreenDisplay = False
R4300Emulator = 1
NoCompiledJump = False
DisableExtraMem = False
EnableDebugger = False
CountPerOp = 0
SaveStatePath = "$1/save"
ScreenshotPath = "$1/save"
SaveSRAMPath = "$1/save"
SharedDataPath = "$1/save"
CFG
}
cfg "$D"
if [ $# -ge 1 ]; then
  S="/tmp/m64-harvest-$1"
  mkdir -p "$S/core/projects/unix"
  cp "$LIB" "$S/core/projects/unix/"
  cp "$D/m64cov" "$D/covinput.dylib" "$D/m64nullvideo.dylib" "$S/"
  cfg "$S"
  echo "built $D, shard emulator $S"
else
  echo "built $D"
fi
