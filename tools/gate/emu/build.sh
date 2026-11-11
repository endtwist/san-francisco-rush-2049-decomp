#!/bin/bash
# tools/gate/emu/build.sh — build the snapfree emulator driver into $M64SF (default /tmp/m64-snapfree).
# Development only (docs/075). Needs Homebrew mupen64plus 2.6.0 and a base config (/tmp/m64cfg3).
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
CTL="${M64SF:-/tmp/m64-snapfree}"
mkdir -p "$CTL"/cfg "$CTL"/home "$CTL"/cap
clang -O1 -I/opt/homebrew/include -o "$CTL/m64sf" "$HERE/m64sf.c"
clang -O1 -shared -I/opt/homebrew/include -o "$CTL/sfinput.dylib" "$HERE/sfinput.c"
[ -f "$CTL/cfg/mupen64plus.cfg" ] || sed -e "s#/tmp/m64ctl#$CTL#g" -e "s#/tmp/texdump#$CTL/texdump#" /tmp/m64cfg3/mupen64plus.cfg > "$CTL/cfg/mupen64plus.cfg"
echo "built $CTL/m64sf"
