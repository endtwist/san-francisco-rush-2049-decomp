#!/bin/bash
# game/battle/test/prod.sh: production battle build check. Builds battle_adapters.c (battle sources, BX_ON_PP) with the
# production port library, lists how every battle external resolves (hand port, registry port, shim) and smoke-runs the
# battle frame on real RDRAM dumps.
GC_TREE=$(cd "$(dirname "$0")/../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -e
HERE="$(cd "$(dirname "$0")/.." && pwd)"
GC="$HERE/.."
GCB="${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}"
make -s -C "$GC/runtime" lib GC_BUILD_DIR="$GCB" >/dev/null
OUT="$GCB/battle-prod"; mkdir -p "$OUT/w2"
CF="-O2 -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w -I$GC/runtime -I$GC/core -I$GC"
cc $CF -c "$GC/battle/battle_adapters.c" -o "$OUT/battle_adapters.o"
# pending-merge table
PEND="$OUT/w2_pending.c"; OBJS=""
{ echo '#include "pp_rt.h"'; } > "$PEND"
# every port of the other batches is in the production registry (game/runtime), so nothing is pending a merge
LIST=""; NAMES=""
echo "const PPPortInfo *const bx_w2_pending[] = {$LIST 0 };" >> "$PEND"
echo "const char *const bx_w2_pending_batch[] = {$NAMES 0 };" >> "$PEND"
cc $CF -c "$PEND" -o "$OUT/w2_pending.o"
cc $CF -o "$OUT/prod_check" "$HERE/test/prod_check.c" "$OUT/battle_adapters.o" "$OUT/w2_pending.o" $OBJS \
   "$GCB/ported/libgamecore_ported.a" "$GC/core/core.c" "$GC/core/os_shim.c" "$GC/physics/helpers.c" \
   "$GC/physics/pa_flag_reset.c" "$GC/physics/pa_input_smooth.c" "$GC/physics/pa_pre_sub.c" "$GC/physics/physics_host.c" -lz -lm
ADDRS=$(grep -ohE "(ext_call4|ext_callN|bx_ext_invoke)\(0x[0-9A-Fa-f]{8}" "$HERE"/src/*.c "$HERE"/src/*.h | grep -oE "0x[0-9A-Fa-f]{8}" | tr a-f A-F | sed 's/0X//' | sort -u)
set +e
DUMPS=""
for d in battle_k1 battle_k2 battle_k3 battle_k7 battle_start; do DUMPS="$DUMPS -dump $HERE/fixtures/$d.bin.gz"; done
"$OUT/prod_check" $DUMPS $ADDRS
