#!/bin/bash
# tools/objects/mutants.sh — mutation check for the objects ROM oracle.
#
# Each mutant is a one-line (or one-statement) break of a branch that the
# emulator recordings never exercised (the cases an independent review showed
# surviving with ALL PASS, docs/051), plus a few in the trigger / palette code
# that only the oracle reaches. For every mutant: copy the sources, apply the
# substitution (must match exactly once), build, run test_oracle. The mutant
# must be KILLED (oracle exits nonzero). The emulator-sequence tests are also
# run per mutant and reported for information (most of these mutants survive
# them, which is why the oracle exists).
#
# Usage: mutants.sh <rdram_full.bin> <objseq_r3.bin> <objstatic_r3.bin> <texseq_t1.bin> <texstatic_t1.bin>
# Exit 0 only if every mutant is killed by the oracle.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
. "$ROOT/tools/refactor/tree.sh"   # GC_TREE -> GC (default game; a scratch copy: tools/refactor/tree.sh)
SRC="$GC/objects"
CORE="$GC/core"
FULL=$1; SEQ=$2; ST=$3; TSEQ=$4; TST=$5
FUZZ=${MUTANT_FUZZ:-1500}
W="${TMPDIR:-/tmp}/gc_obj_mut_$$"
trap 'rm -rf "$W"' EXIT
CC="${CC:-cc}"
CFLAGS="-std=c11 -O2 -Wall -Wno-unused-parameter -ffp-contract=off -fno-fast-math"

MUTANTS_FILE="$HERE/mutants.txt"   # name|file|perl substitution

killed=0; total=0; bad=0
printf "%-28s %-8s %s\n" "mutant" "oracle" "emulator-seq tests"
while IFS='|' read -r name file sub; do
    [ -z "$name" ] && continue
    total=$((total + 1))
    D="$W/$name"; mkdir -p "$D/objects/test" "$D/core"
    cp "$SRC"/*.c "$SRC"/*.h "$D/objects/"; cp "$SRC"/test/mipsi.[ch] "$D/objects/test/"
    cp "$CORE"/core.[ch] "$D/core/"
    n=$(perl -0777 -i -pe "\$c += (${sub}g); END { print STDERR \$c + 0 }" "$D/objects/$file" 2>&1 >/dev/null)
    if [ "$n" != "1" ]; then
        printf "%-28s %-8s (pattern matched %s times)\n" "$name" "NOMATCH" "$n"; bad=$((bad + 1)); continue
    fi
    O="$D/objects"
    if ! $CC $CFLAGS -o "$D/oracle" "$O/test_oracle.c" "$O/anim_path.c" "$O/objmath.c" "$O/texanim.c" \
            "$O/test/mipsi.c" "$D/core/core.c" -lm 2>"$D/build.log"; then
        printf "%-28s %-8s\n" "$name" "NOBUILD"; bad=$((bad + 1)); continue
    fi
    "$D/oracle" "$FULL" "$SEQ" "$FUZZ" >"$D/oracle.log" 2>&1; orc=$?
    $CC $CFLAGS -o "$D/tobj" "$O/test_objects.c" "$O/anim_path.c" "$O/objmath.c" "$D/core/core.c" -lm 2>/dev/null
    $CC $CFLAGS -o "$D/ttex" "$O/test_texanim.c" "$O/texanim.c" "$D/core/core.c" -lm 2>/dev/null
    "$D/tobj" "$SEQ" "$ST" >/dev/null 2>&1; e1=$?
    "$D/ttex" "$TSEQ" "$TST" >/dev/null 2>&1; e2=$?
    emu="survives"; { [ $e1 -ne 0 ] || [ $e2 -ne 0 ]; } && emu="killed"
    if [ $orc -ne 0 ]; then killed=$((killed + 1)); v="KILLED"; else v="SURVIVED"; bad=$((bad + 1)); fi
    printf "%-28s %-8s %s\n" "$name" "$v" "$emu"
done < <(grep -v '^#' "$MUTANTS_FILE")
echo "mutants: $killed / $total killed by the ROM oracle"
[ $bad -eq 0 ]
