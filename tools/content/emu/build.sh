#!/bin/bash
# Build the content agent's private emulator driver into /tmp/m64-content
# (copies of /tmp/m64ctl/m64play.c + m64fakeinput.c with the control dir moved;
# m64c adds shot/dump/poke/pokeb/pokeh commands). Needs Homebrew mupen64plus 2.6.0.
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
CTL=/tmp/m64-content
mkdir -p "$CTL"/{cfg,cfg_rice,home,dumps,shots,states}
clang -O1 -I/opt/homebrew/include -o "$CTL/m64c" "$HERE/m64c.c"
clang -O1 -shared -I/opt/homebrew/include -o "$CTL/m64fakeinput.dylib" "$HERE/m64fakeinput.c"
if [ ! -f "$CTL/cfg/mupen64plus.cfg" ]; then
  sed -e 's#/tmp/m64ctl#/tmp/m64-content#g' -e 's#/tmp/texdump#/tmp/m64-content/texdump#' /tmp/m64cfg3/mupen64plus.cfg > "$CTL/cfg/mupen64plus.cfg"
  sed -e 's/^DumpTexturesToFiles = 0/DumpTexturesToFiles = 1/' "$CTL/cfg/mupen64plus.cfg" > "$CTL/cfg_rice/mupen64plus.cfg"
fi
echo "built $CTL/m64c; create states/tracksel.st by navigating to SELECT TRACK (emu.py) and 'save'"
