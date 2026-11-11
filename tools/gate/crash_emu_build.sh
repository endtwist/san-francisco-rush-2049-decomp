#!/bin/bash
# tools/gate/crash_emu_build.sh — build the crash10 emulator driver (tools/gate/crash_m64.c) and the
# snapfree input plugin into $M64CRASH (default /tmp/m64-crash10). DEVELOPMENT ONLY (docs/078).
# Needs Homebrew mupen64plus 2.6.0 and the base config /tmp/m64cfg3 (tools/gate/emu/build.sh).
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
CTL="${M64CRASH:-/tmp/m64-crash10}"
mkdir -p "$CTL"/{cfg,home,cap}
clang -O2 -I/opt/homebrew/include -o "$CTL/m64sf" "$HERE/crash_m64.c" -lz
clang -O1 -shared -I/opt/homebrew/include -o "$CTL/sfinput.dylib" "$HERE/emu/sfinput.c"
[ -f "$CTL/cfg/mupen64plus.cfg" ] || sed -e "s#/tmp/m64ctl#$CTL#g" -e "s#/tmp/texdump#$CTL/texdump#" /tmp/m64cfg3/mupen64plus.cfg > "$CTL/cfg/mupen64plus.cfg"
echo "built $CTL/m64sf"
