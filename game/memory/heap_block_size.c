/*
 * heap_block_size — returns the size of the block that holds an address.
 *
 * Under the heap lock, finds the heap for the payload (heap_find) and then the tag-0 block
 * (heap_block_find) and returns the block's size. A handle slot is followed to its payload by the
 * block lookup.
 *
 * ROM: 0x8009731C (104 bytes)
 */
#include "native/types.h"
#include "native/nat_host.h"

u32 pp_heap_block_size(const void *payload);
Heap *pp_heap_find(const void *payload);   /* heap_find.c */
Block *heap_block_find(Heap *heap, const void *payload, s32 tag);   /* heap_block_find.c */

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
