#!/bin/sh
# tools/native/core_tests.sh [BUILD_DIR] -- the standalone tests of the native state (game/native): no game runtime is linked, nothing
# is recorded. Each program is built with AddressSanitizer and UBSan.
#   ser_test    the serializer: random RDRAM images round-trip byte for byte, one native home per byte, pointer statistics
#   tree_test   a heap object graph made by nat_obj_at, walked by the converted tree_walk of tools/native/proof, exported again
#   heap_test   the native heap against the game's own heap functions (game/memory/heap_*.c): 5 operations, random sequences
#   sample_test SampleSource / SampleBank (game/native/loaders/nl_samplebank.h): the word codec round-trips 80 million words; the real sample bank
#               (resource 9) read through a BANK source equals the file (the bank part is skipped without the resources folder)
#   res_test    the 183 resources loaded by the native loaders into the native heap, address map checked against the loaders' own
#               (needs the resources folder, which is ROM-derived: skipped when RESOURCES_DIR does not exist)
# The whole-game acceptance is G-ram with the adapter: tools/refactor/gram.py --native-head (plans/native-conversion.md).
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
B=${1:-${TMPDIR:-/tmp}/native-core-tests}
B=$(echo "$B" | sed 's#//*#/#g; s#/$##')
mkdir -p "$B"
G=$ROOT/game
CF="-std=gnu11 -O1 -g -fsanitize=address,undefined -fwrapv -I$G/runtime -I$G/core -I$G"
NAT="$G/native/native_layout.c $G/native/native_ser.c"
M=$G/memory
echo "== ser_test (random images)"
cc $CF $NAT "$HERE/ser_test.c" -lm -o "$B/ser_test" 2>/dev/null
"$B/ser_test" --random 4 1
echo "== tree_test"
cc $CF $NAT "$HERE/proof/tree_walk.c" "$HERE/tree_test.c" -lm -o "$B/tree_test" 2>/dev/null
"$B/tree_test"
echo "== heap_test (the game's heap functions as reference)"
cc $CF $NAT "$G/native/nat_heap.c" "$HERE/heap_test.c" $M/heap_init.c $M/heap_alloc.c $M/heap_alloc_top.c $M/heap_alloc_at.c $M/heap_free.c \
   $M/heap_block_size.c $M/heap_find.c $M/heap_block_find.c $M/heap_poison.c -lm -o "$B/heap_test" 2>/dev/null
"$B/heap_test" 600 1 6
RES=${RESOURCES_DIR:-$ROOT/Rush2049-Mac/Resources}
if [ -d "$RES/data/res" ]; then
  echo "== res_test (183 resources on the native heap)"
  cc $CF $NAT "$G/native/nat_heap.c" "$G/native/nat_res.c" "$G"/native/loaders/*.c "$HERE/res_test.c" -lz -lm -o "$B/res_test" 2>/dev/null
  "$B/res_test" "$RES"
else
  echo "== res_test skipped: no $RES/data/res"
fi
echo "== sample_test (SampleSource codec, SampleBank reads)"
cc $CF $NAT "$G"/native/loaders/*.c "$HERE/sample_test.c" -lz -lm -o "$B/sample_test" 2>/dev/null
"$B/sample_test" "$RES"
