#!/bin/bash
# gamecore/objects/test.sh — build + run the animated-object validations.
# Exit 0 only if every validation passes (SKIP counts as pass when a fixture
# is missing). Runs from any cwd.
GC_TREE=$(cd "$(dirname "$0")/.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -e
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
GC="$(cd "$HERE/.." && pwd)"
OUT="${TMPDIR:-/tmp}/gc_objects_$$"
mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT
CC="${CC:-cc}"
CFLAGS="-std=c11 -O2 -Wall -Wextra -Wno-unused-parameter -ffp-contract=off -fno-fast-math"

$CC $CFLAGS -o "$OUT/test_objects" \
    "$HERE/test_objects.c" "$HERE/anim_path.c" "$HERE/objmath.c" "$GC/core/core.c" -lm

SEQ="$HERE/fixtures/objseq_r3.bin.gz"
if [ ! -f "$SEQ" ]; then echo "SKIP: missing $SEQ"; exit 0; fi
gzip -dc "$SEQ" > "$OUT/objseq_r3.bin"
"$OUT/test_objects" "$OUT/objseq_r3.bin" "$HERE/fixtures/objstatic_r3.bin"

$CC $CFLAGS -o "$OUT/test_texanim" \
    "$HERE/test_texanim.c" "$HERE/texanim.c" "$GC/core/core.c" -lm
TEX="$HERE/fixtures/texseq_t1.bin.gz"
if [ -f "$TEX" ]; then
    gzip -dc "$TEX" > "$OUT/texseq_t1.bin"
    "$OUT/test_texanim" "$OUT/texseq_t1.bin" "$HERE/fixtures/texstatic_t1.bin"
else
    echo "SKIP: missing $TEX"
fi

# ROM oracle: original MIPS code (from a full race RDRAM dump) in an
# interpreter vs the C on synthetic + real start states (see test_oracle.c)
FULL="$HERE/fixtures/rdram_r3_full.bin.gz"
TOOLS="$(cd "$GC/../tools/objects" && pwd)"
if [ -f "$FULL" ]; then
    $CC $CFLAGS -o "$OUT/test_oracle" "$HERE/test_oracle.c" "$HERE/anim_path.c" "$HERE/objmath.c" \
        "$HERE/texanim.c" "$HERE/test/mipsi.c" "$GC/core/core.c" -lm
    gzip -dc "$FULL" > "$OUT/rdram_r3_full.bin"
    "$OUT/test_oracle" "$OUT/rdram_r3_full.bin" "$OUT/objseq_r3.bin" 2>&1 | grep -v '^STUB:'
    [ "${PIPESTATUS[0]}" -eq 0 ] || { echo "objects: oracle FAILED"; exit 1; }
    # mutation check: breaking each previously-unexercised branch must make
    # the oracle fail (set OBJECTS_SKIP_MUTANTS=1 to skip, ~1 min)
    if [ -z "${OBJECTS_SKIP_MUTANTS:-}" ] && [ -f "$TEX" ]; then
        TMPDIR="$OUT" "$TOOLS/mutants.sh" "$OUT/rdram_r3_full.bin" "$OUT/objseq_r3.bin" \
            "$HERE/fixtures/objstatic_r3.bin" "$OUT/texseq_t1.bin" "$HERE/fixtures/texstatic_t1.bin"
    fi
else
    echo "SKIP: missing $FULL (ROM oracle)"
fi

if command -v python3 >/dev/null 2>&1; then
    python3 "$TOOLS/check_rom_paths.py" "$SEQ" "$HERE/assets/track1_anim_paths.json"
else
    echo "SKIP: python3 missing (ROM path check)"
fi
echo "objects: ALL PASS"
