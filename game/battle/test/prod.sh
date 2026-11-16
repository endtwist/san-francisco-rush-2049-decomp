#!/bin/bash
# gamecore/battle/test/prod.sh — production battle build check (docs/068):
# battle_adapters.c (battle sources, BX_ON_PP) + gamecore/ported production
# library; lists how every battle external resolves and smoke-runs the frame.
#
# Wave-2 ports that are oracle-PASS in gamecore/wave2/<batch>/gen but not yet
# merged into gamecore/ported's registry (the merge belongs to the gatefix
# owner) are compiled here from their own gen/ sources, unmodified, and
# offered as a "pending merge" table behind the hand ports — i.e. this is the
# post-merge production composition. Resolution lines say which batch.
#   ./prod.sh            post-merge composition (wave-2 batches ui loop vehicle world)
#   ./prod.sh --nowave2  gamecore/ported alone (shows what the merge must bring)
GC_TREE=$(cd "$(dirname "$0")/../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -e
HERE="$(cd "$(dirname "$0")/.." && pwd)"
GC="$HERE/.."
GCB="${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}"
W2B="ui loop vehicle world"
[ "$1" = "--nowave2" ] && W2B=""
make -s -C "$GC/runtime" lib GC_BUILD_DIR="$GCB" >/dev/null
OUT="$GCB/battle-prod"; mkdir -p "$OUT/w2"
CF="-O2 -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w -I$GC/runtime -I$GC/core -I$GC"
cc $CF -c "$GC/battle/battle_adapters.c" -o "$OUT/battle_adapters.o"
# pending-merge table
PEND="$OUT/w2_pending.c"; OBJS=""
{ echo '#include "pp_rt.h"'; } > "$PEND"
LIST=""; NAMES=""
for b in $W2B; do
  # the batch's former gen/*.c, now in their subsystem directories (tools/refactor/layout.py; docs/133)
  for f in $(python3 "$GC/../tools/refactor/layout.py" glob "$GC" "wave2/$b/gen/*.c"); do
    n=$(basename "$f" .c); [ "$n" = registry ] && continue
    sym=$(grep -oE "^const PPPortInfo pp_info_[A-Za-z0-9_]+" "$f" | head -1 | sed 's/const PPPortInfo //')
    [ -z "$sym" ] && continue
    o="$OUT/w2/${b}_$n.o"
    [ "$o" -nt "$f" ] || cc $CF -c "$f" -o "$o"
    OBJS="$OBJS $o"
    echo "extern const PPPortInfo $sym;" >> "$PEND"
    LIST="$LIST &$sym,"; NAMES="$NAMES \"$b\","
  done
done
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
