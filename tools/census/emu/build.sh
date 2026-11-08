#!/bin/bash
# Census agent's private emulator: patched mupen64plus core (PI-DMA write log, env M64_PILOG)
# built from a COPY of harness/m64core-dbg in /tmp/m64-census/core, plus this frontend.
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
CTL=/tmp/m64-census
mkdir -p "$CTL"/{cfg,home,states,shots,logs}
if [ ! -f "$CTL/core/projects/unix/libmupen64plus.dylib" ]; then
  cp -R "$HERE/../../../harness/m64core-dbg" "$CTL/core"
  python3 "$HERE/patch_core.py" "$CTL/core/src/device/rcp/pi/pi_controller.c"
  (cd "$CTL/core/projects/unix" && make clean && make all -j10)
fi
clang -O1 -I/opt/homebrew/include -o "$CTL/m64census" "$HERE/m64census.c"
clang -O1 -shared -I/opt/homebrew/include -o "$CTL/m64fakeinput.dylib" "$HERE/m64fakeinput.c"
[ -f "$CTL/cfg/mupen64plus.cfg" ] || sed -e 's#/tmp/m64ctl#/tmp/m64-census#g' -e 's#/tmp/texdump#/tmp/m64-census/texdump#' /tmp/m64cfg3/mupen64plus.cfg > "$CTL/cfg/mupen64plus.cfg"
echo built
