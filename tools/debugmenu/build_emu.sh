#!/bin/sh
# Builds the private emulator driver into /tmp/m64-debugmenu (never /tmp/m64ctl).
set -e
D=$(cd "$(dirname "$0")" && pwd); O=/tmp/m64-debugmenu; mkdir -p $O/cfg $O/save
INC=/opt/homebrew/include/mupen64plus
cc -O1 -I$INC -o $O/m64dm "$D/m64dm.c" -Wl,-export_dynamic
cc -O1 -I$INC -dynamiclib -undefined dynamic_lookup -o $O/m64dminput.dylib "$D/m64dminput.c"
[ -f $O/cfg/mupen64plus.cfg ] || { cp /tmp/m64-frontend/cfg/mupen64plus.cfg $O/cfg/ &&
  sed -i '' 's#"/tmp/m64ctl"#"/tmp/m64-debugmenu"#; s#"/tmp/texdump"#"/tmp/m64-debugmenu"#; s#SaveSRAMPath = ""#SaveSRAMPath = "/tmp/m64-debugmenu/save"#' $O/cfg/mupen64plus.cfg; }
echo built $O/m64dm
