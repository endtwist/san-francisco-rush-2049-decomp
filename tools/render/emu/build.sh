#!/bin/bash
# Build the renderer lane's private emulator driver into /tmp/m64-render
# (copy of tools/content/emu with the control dir moved + the "pair" command).
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
CTL=/tmp/m64-render
mkdir -p "$CTL"/{cfg,home,dumps,shots,states}
clang -O1 -I/opt/homebrew/include -o "$CTL/m64r" "$HERE/m64r.c"
clang -O1 -shared -I/opt/homebrew/include -o "$CTL/m64fakeinput.dylib" "$HERE/m64fakeinput.c"
if [ ! -f "$CTL/cfg/mupen64plus.cfg" ]; then
  sed -e 's#/tmp/m64-content#/tmp/m64-render#g' /tmp/m64-content/cfg/mupen64plus.cfg > "$CTL/cfg/mupen64plus.cfg"
fi
for s in tracksel carsel; do [ -f "$CTL/states/$s.st" ] || cp "/tmp/m64-content/states/$s.st" "$CTL/states/" 2>/dev/null || true; done
echo "built $CTL/m64r"
