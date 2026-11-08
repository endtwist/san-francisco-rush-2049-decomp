#!/bin/sh
# Build the unlocks-agent emulator harness into /tmp/m64-unlocks (never /tmp/m64ctl).
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
OUT=/tmp/m64-unlocks
mkdir -p "$OUT/cfg"
mkdir -p "$OUT/save"
# start from the frontend agent's config, then point every write path at $OUT
[ -f "$OUT/cfg/mupen64plus.cfg" ] || cp /tmp/m64-frontend/cfg/mupen64plus.cfg "$OUT/cfg/"
sed -i '' -e "s#^SaveStatePath = .*#SaveStatePath = \"$OUT\"#" -e "s#^ScreenshotPath = .*#ScreenshotPath = \"$OUT\"#" \
    -e "s#^SaveSRAMPath = .*#SaveSRAMPath = \"$OUT/save\"#" "$OUT/cfg/mupen64plus.cfg"
INC=/opt/homebrew/include/mupen64plus
cc -O2 -I"$INC" -o "$OUT/m64ul" "$HERE/m64ul.c"
cc -O2 -I"$INC" -dynamiclib -undefined dynamic_lookup -o "$OUT/m64ulinput.dylib" "$HERE/m64ulinput.c"
echo built "$OUT/m64ul" "$OUT/m64ulinput.dylib"
