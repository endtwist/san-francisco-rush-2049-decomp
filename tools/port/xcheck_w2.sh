#!/bin/sh
# tools/port/xcheck_w2.sh BATCH BATCH_DIR BUILD_DIR -- CASEFILE... -- ORACLE_OPTS...
#
# Hand-vs-ROM cross-check of the wave-2 functions a hand adapter shadows in the
# merged production dispatch (docs/071 sec. 1: a hand port wins over the
# generated/wave-2 port only where it agrees with the ROM). Called by a wave-2
# batch test.sh AFTER tools/port/w2_evidence.sh (whose relinked objects it
# reuses): relinks them with the shared driver game/runtime/oracle.c, the
# REAL hand adapters (the game/*/*_adapters.c registries: every lane, the hand-port sources
# they need, the host shims) instead of the batch's empty hand stub, and runs
# the batch's cases of every shadowed function with -x. Exit 1 if any hand port
# disagrees with the ROM on a line where the batch's port is compared.
set -u
BATCH=$1; D=$2; B=$3; shift 3
[ "${1:-}" = "--" ] && shift
CASES=""
while [ $# -gt 0 ] && [ "$1" != "--" ]; do CASES="$CASES $1"; shift; done
[ "${1:-}" = "--" ] && shift
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
. "$ROOT/tools/refactor/tree.sh"   # GC_TREE -> GC (default game; a scratch copy: tools/refactor/tree.sh)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/$GC_TREE_NAME-build}
GCB=$(echo "$GCB" | sed 's#//*#/#g; s#/$##')
E="$B/evidence"; X="$B/xcheck"
mkdir -p "$X"
[ -f "$E/objs.txt" ] || { echo "SKIP wave2/$BATCH xcheck: no evidence build ($E/objs.txt)"; exit 0; }
PB="$GCB/ported"
# the production hand objects (built by game/runtime's lib target)
make -s -C "$GC_PROD" GC_BUILD_DIR="$GCB" lib >/dev/null 2>"$X/make.log" || { echo "FAIL wave2/$BATCH xcheck: ported lib build"; exit 1; }
HOBJS=$(ls "$PB"/obj/hand/*.o "$PB"/obj/gen_hand/hand_discovered.o)
# hand-port sources (HAND_SRCS) + shim deps, compiled by the ported Makefile under host/ (core/ excluded:
# the batch links its own core objects)
for f in helpers pa_flag_reset pa_input_smooth pa_pre_sub physics_host; do
  make -s -C "$GC_PROD" GC_BUILD_DIR="$GCB" "$PB/host/physics/$f.o" >/dev/null 2>&1
done
HOST=$(find "$PB/host" -name '*.o' | grep -v "/host/core/" | sort)
# production shim objects only: shims/test.sh builds its validation drivers (shim_oracle.o, the
# smoke test) into the same directory; they are not part of the library
SHIMS=$(find "$PB/obj/shims" -name "*.o" | grep -vE '/(pp_shim_fallback|shim_oracle|test_shims[a-z_]*)\.o$' | sort)
DEPS=""
BOBJS=$(grep -vE '/(w2_hand_stub|hand_stub|w2_hand_none|hand_none)\.o$' "$E/objs.txt")
cc -o "$X/oracle" $BOBJS "$E/oracle.o" $HOBJS $HOST $SHIMS $DEPS -lz -lm 2>"$X/link.log" \
  || { tail -20 "$X/link.log"; echo "FAIL wave2/$BATCH xcheck: link ($X/link.log)"; exit 1; }
# functions of this batch that a hand adapter shadows: names from the merged manifest
# the merged manifest: generated into the build dir (porting-era layout) or checked in (runtime/, docs/133)
MAN="$PB/merge/manifest.tsv"; [ "$GC_LAYOUT" = old ] || MAN="$GC_PROD/manifest.tsv"
awk -F'\t' -v b="wave2/$BATCH" '$6 == b {print $1, $2}' "$MAN" > "$X/batch.txt"
make -s -C "$GC_PROD" GC_BUILD_DIR="$GCB" "$PB/regcheck" >/dev/null 2>&1 && "$PB/regcheck" "$X/dispatch.tsv" >/dev/null 2>&1
[ -f "$X/dispatch.tsv" ] || { echo "FAIL wave2/$BATCH xcheck: no production dispatch table (regcheck)"; exit 1; }
awk -F'\t' '$6 == "hand" {print $1}' "$X/dispatch.tsv" | sort -u > "$X/hand.txt"
F=$(awk 'NR == FNR {h[$1] = 1; next} ($1 in h) {print $2}' "$X/hand.txt" "$X/batch.txt" | paste -sd, -)
if [ -z "$F" ]; then echo "PASS wave2/$BATCH xcheck: no function of this batch is shadowed by a hand port"; exit 0; fi
cat $CASES > "$X/cases.txt"
ROOT="$ROOT" "$X/oracle" "$X/cases.txt" -k "$E/known.txt" -z "$HERE/data/fninfo.tsv" -f "$F" -x -q "$@" >"$X/oracle.log" 2>&1
grep '^XCHECK' "$X/oracle.log" | sed "s/^/  /"
if grep -q '^XCHECK.*(DIVERGES)' "$X/oracle.log"; then
  echo "FAIL wave2/$BATCH xcheck: a hand port that disagrees with the ROM shadows this batch's port in production (demote it or fix it)"; exit 1
fi
echo "PASS wave2/$BATCH xcheck: shadowed functions $F"
exit 0
