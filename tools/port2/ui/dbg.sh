#!/bin/sh
# tools/port2/ui/dbg.sh NAME~TAG DUMP PARENT|direct [HIT] [args=MAP] — build + run the
# divergence debugger (tools/port2/ui/dbg.c) against the variant objects of vtest.py.
set -e
H=$(cd "$(dirname "$0")" && pwd); ROOT=$(cd "$H/../../.." && pwd)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/gamecore-build}; VT="$GCB/wave2-ui/vt"
RT="$ROOT/gamecore/ported/rt"
F="-O1 -g -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w -I$RT -I$ROOT/gamecore/core -I$ROOT/gamecore"
cc $F -c "$H/dbg.c" -o "$VT/dbg.o"
cc -o "$VT/dbg" "$VT/dbg.o" $(find "$VT/v" -name '*.o') "$VT/registry_variants.o" "$VT/rt/pp_registry.o" "$VT/rt/mipsi.o" \
   "$VT/host/core/core.o" "$VT/host/core/os_shim.o" "$VT/support/hand_none.o" -lz -lm
D=$2; case "$D" in /*) ;; *) D="$ROOT/$D";; esac
N=$1; shift 2
cat "$ROOT/gamecore/wave2/ui/test/ipa_maps_ui.txt" "$ROOT/gamecore/ported/test/ipa_maps.txt" > "$VT/ipa_maps.txt"
exec "$VT/dbg" "$N" "$D" "$@" -ipa "$VT/ipa_maps.txt"
