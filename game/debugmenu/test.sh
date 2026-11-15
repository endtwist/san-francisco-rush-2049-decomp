#!/bin/sh
# gamecore/debugmenu validation (docs/055). Exit 0 only if every check passes.
#  - differential: C port vs the ROM's own code (vendored mipsi oracle) on
#    emulator RDRAM dumps (fixtures/*.bin.gz), identical calls/returns/RDRAM
#  - emulator replay: button scripts of real mupen64plus runs reproduce the
#    emulator's selection / next-state / unlock trace
#  - ROM provenance: ovl1 in the dumps == ovl1 inflated from the ROM
# Needs the ROM for the provenance checks ($GC_ROM or the repo copy); those
# print SKIP without it.
GC_TREE=$(cd "$(dirname "$0")/.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
CC=${CC:-cc}
WORK=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}/debugmenu
mkdir -p "$WORK"
ROM=${GC_ROM:-$HERE/../../San Francisco Rush 2049 (USA).z64}
for f in mainmenu_rom mainmenu_patched_L midway_allC; do
    if [ ! -f "$HERE/fixtures/$f.bin.gz" ]; then echo "SKIP: fixture $f.bin.gz missing"; exit 0; fi
    gzip -dc "$HERE/fixtures/$f.bin.gz" > "$WORK/$f.bin"
done
cp "$HERE"/fixtures/emu_run*_*.txt "$HERE"/fixtures/emu_run*_*.log "$WORK"/
CFLAGS="-std=c11 -O1 -Wall -Wextra -Werror -Wno-unused-parameter -ffp-contract=off -fno-strict-aliasing"
$CC $CFLAGS -o "$WORK/dm_diff" \
    "$HERE/debugmenu.c" "$HERE/../core/core.c" "$HERE/../core/os_shim.c" \
    "$HERE/test/dm_diff.c" "$HERE/test/mipsi.c" "$HERE/test/fe_ram.c" -lz -lm
"$WORK/dm_diff" "$WORK" "$ROM"
