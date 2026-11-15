#!/bin/bash
# gamecore/physics/test/run_physai.sh — build + run the physai ROM-vs-C oracle
# (docs/067) over the real-state and designed case files test/cases_physai_*.txt.
#   PHYSAI_MUTATION=1  also run the mutation check (test/mutate_physai.py)
#   ONLY=name[,name]   restrict to targets
# Exit 0 only if every differential agrees (and, with mutation, >= 80 % kill).
GC_TREE=$(cd "$(dirname "$0")/../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -e
D=$(cd "$(dirname "$0")" && pwd)
P=$(cd "$D/.." && pwd)
G=$(cd "$P/.." && pwd)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}/physai
mkdir -p "$GCB"
R=$(cd "$G/.." && pwd)
# the archived states (dumps/physai: hard links + MANIFEST.sha256, docs/067)
if [ -z "${DUMPS:-}" ]; then
  if [ -f "$R/dumps/physai/MANIFEST.sha256" ]; then DUMPS=$R/dumps/physai; else DUMPS=$R/dumps; fi
fi
export DUMPS
if [ -f "$DUMPS/MANIFEST.sha256" ]; then
  if ! (cd "$DUMPS" && shasum -a 256 -c --quiet MANIFEST.sha256); then
    echo "FAIL physai: archived states differ from dumps/physai/MANIFEST.sha256"; exit 1
  fi
fi
CC=${CC:-cc}
SRCS="$(ls "$P"/pa_*.c) $(ls "$G"/ai/ai_*.c 2>/dev/null || true)"
$CC -O2 -std=gnu11 -ffp-contract=off -fwrapv -fno-strict-aliasing -Wall -Wno-unused-parameter \
    -I"$G" -I"$G/core" -I"$G/ported/rt" -o "$GCB/oracle_physai" \
    "$D/oracle_physai.c" $SRCS ${PHYSAI_EXTRA_SRC:-} "$G/ported/rt/pp_registry.c" "$G/ported/rt/pp_fallback_rom.c" \
    "$G/ported/rt/mipsi.c" "$G/core/core.c" "$G/core/os_shim.c" -lz -lm
cat "$D"/cases_physai_*.txt >"$GCB/cases_physai.txt"
set +e
"$GCB/oracle_physai" "$GCB/cases_physai.txt" -m "$G/ported/test/capture_maps.txt" -m "$D/ipa_maps_physai.txt" ${ONLY:+-f $ONLY} -c "$GCB/branches_unexecuted.txt"; rc=$?
rc2=0
if [ "${PHYSAI_MUTATION:-0}" = 1 ]; then
  GC_BUILD_DIR="$GCB" python3 "$D/mutate_physai.py" "$GCB/cases_physai.txt" ${ONLY:+--only $ONLY}; rc2=$?
fi
[ $rc -eq 0 ] && [ $rc2 -eq 0 ]
