#!/bin/bash
# Build coverage/3's private emulator driver into /tmp/m64-cov3 (copy of
# tools/content/emu with the control dir moved; never touches /tmp/m64ctl).
GC_TREE=$(cd "$(dirname "$0")/../../../../../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
CTL=/tmp/m64-cov3
mkdir -p "$CTL"/{cfg,home,dumps,shots,states}
clang -O1 -I/opt/homebrew/include -o "$CTL/m64c" "$HERE/m64c.c"
clang -O1 -shared -I/opt/homebrew/include -o "$CTL/m64fakeinput.dylib" "$HERE/m64fakeinput.c"
if [ ! -f "$CTL/cfg/mupen64plus.cfg" ]; then
  sed -e 's#/tmp/m64ctl#/tmp/m64-cov3#g' -e 's#/tmp/texdump#/tmp/m64-cov3/texdump#' /tmp/m64cfg3/mupen64plus.cfg > "$CTL/cfg/mupen64plus.cfg"
fi
echo "built $CTL/m64c"
