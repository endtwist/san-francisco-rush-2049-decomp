/*
 * heap_block_size — returns the size of the block that holds an address.
 *
 * Under the heap lock, finds the heap for the address (heap_find) and then the
 * tag-0 block (heap_block_find) and returns the block's size field (+12). The
 * file included a private copy of heap_find (0x80095F8C).
 *
 * ROM: 0x8009731C (104 bytes)
 *
 * Native: the heap and the block are the native Heap / Block objects (pp_heap_find, heap_block_find); the argument is the payload pointer
 * (a handle slot is followed to its payload by the block lookup).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"

u32 pp_heap_block_size(const void *payload);
Heap *pp_heap_find(const void *payload);   /* heap_find.c */
Block *heap_block_find(Heap *heap, const void *payload, s32 tag);   /* heap_block_find.c */

/* heap_block_size @ 0x8009731C */
u32 pp_heap_block_size(const void *payload)
{
    Heap *heap;
    Block *block;
    u32 result;

    nat_heap_lock_take();
    heap = pp_heap_find(payload);
    block = heap_block_find(heap, payload, 0);
    result = block->size;
    nat_heap_lock_give();
    return result;
}

PPRet pp_thunk_heap_block_size(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_heap_block_size(nat_map_host(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_heap_block_size = { "heap_block_size", 0x8009731Cu, "i", 'i', 32, pp_thunk_heap_block_size, 'g' };
