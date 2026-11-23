#!/bin/sh
# game/frontend/test/heap_block_resize_test.sh [BUILD_DIR [OPS [SEEDS]]] -- the native heap_block_resize against the game's port of it
# (the unconverted file of native/core, from git), random heaps, ASan + UBSan. No ROM-derived data.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
B=${1:-${TMPDIR:-/tmp}/heap-resize-test}
OPS=${2:-1500}
SEEDS=${3:-40}
mkdir -p "$B"
G=$ROOT/game
M=$G/memory
git -C "$ROOT" show native/core:game/frontend/heap_block_resize.c > "$B/ref_resize.c"
CF="-std=gnu11 -O1 -g -fsanitize=address,undefined -fwrapv -I$G/runtime -I$G/core -I$G"
cc $CF -Dpp_heap_block_resize=ref_resize -Dpp_thunk_heap_block_resize=ref_thunk -Dpp_info_heap_block_resize=ref_info -c "$B/ref_resize.c" -o "$B/ref_resize.o" 2>/dev/null
cc $CF "$G/native/native_layout.c" "$G/native/native_ser.c" "$ROOT/tools/native/callbacks_stub.c" "$G/native/nat_heap.c" "$HERE/heap_block_resize_test.c" "$G/frontend/heap_block_resize.c" "$B/ref_resize.o" \
   $M/heap_init.c $M/heap_alloc.c $M/heap_alloc_top.c $M/heap_free.c $M/heap_find.c $M/heap_block_find.c $M/heap_poison.c -lm -o "$B/heap_block_resize_test" 2>"$B/cc.log" || { tail -30 "$B/cc.log"; exit 1; }
"$B/heap_block_resize_test" "$OPS" 1 "$SEEDS"
