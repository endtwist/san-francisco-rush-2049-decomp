#!/bin/bash
# Private emulator copy for the stunt/obstacle extraction (docs/053).
# Sources = tools/content/emu with the control dir moved to /tmp/m64-stunt.
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
CTL=/tmp/m64-stunt
mkdir -p "$CTL"/{cfg,cfg_rice,home,dumps,shots,states}
clang -O1 -I/opt/homebrew/include -o "$CTL/m64c" "$HERE/m64c.c"
clang -O1 -shared -I/opt/homebrew/include -o "$CTL/m64fakeinput.dylib" "$HERE/m64fakeinput.c"
if [ ! -f "$CTL/cfg/mupen64plus.cfg" ]; then
  sed 's#/tmp/m64-content#/tmp/m64-stunt#g' /tmp/m64-content/cfg/mupen64plus.cfg > "$CTL/cfg/mupen64plus.cfg"
  sed 's#/tmp/m64-content#/tmp/m64-stunt#g' /tmp/m64-content/cfg_rice/mupen64plus.cfg > "$CTL/cfg_rice/mupen64plus.cfg"
fi
[ -f "$CTL/states/tracksel.st" ] || cp /tmp/m64-content/states/tracksel.st "$CTL/states/"
echo "built $CTL/m64c"
