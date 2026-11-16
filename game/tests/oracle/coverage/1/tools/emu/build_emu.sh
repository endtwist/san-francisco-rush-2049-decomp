#!/bin/sh
# Builds the coverage/1 emulator driver into /tmp/m64-cov1 (never /tmp/m64ctl). One instance at a time.
GC_TREE=$(cd "$(dirname "$0")/../../../../../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -e
D=$(cd "$(dirname "$0")" && pwd); O=/tmp/m64-cov1; mkdir -p $O/cfg $O/save
INC=/opt/homebrew/include/mupen64plus
cc -O1 -I$INC -o $O/m64cov "$D/m64cov.c" -Wl,-export_dynamic
cc -O1 -I$INC -dynamiclib -undefined dynamic_lookup -o $O/m64covinput.dylib "$D/m64covinput.c"
[ -f $O/cfg/mupen64plus.cfg ] || { cp "$D/mupen64plus.cfg" $O/cfg/ ; }
echo built $O/m64cov
