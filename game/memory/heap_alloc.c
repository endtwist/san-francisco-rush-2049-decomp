/*
 * heap_alloc — allocates a block from a heap under the heap lock.
 *
 * Takes the heap lock, runs the first-fit allocator with owner 0 and tag 0, releases the lock
 * and returns the payload. A NULL heap selects the default heap.
 *
 * The heap is the Heap object; the first-fit walk and the split of the block are heap_block_alloc
 * (heap_block_alloc.c). The payload is returned as the host bytes of the block the game's allocator
 * chooses (the same block, so the same placement).
 *
 * ROM: 0x80097470 (124 bytes)
 */
#include "native/types.h"
#include "native/nat_heap.h"
#include "native/nat_lock_ids.h"

void *pp_heap_alloc(Heap *heap, u32 size);
void *heap_block_alloc(Heap *heap, u32 size, void *owner, s32 tag);   /* heap_block_alloc.c */

void *pp_heap_alloc(Heap *heap, u32 size)
{
    void *payload;

    nat_lock_take(NAT_LOCK_HEAP);
    heap = heap != NULL ? heap : nat_heap_default();
    payload = heap_block_alloc(heap, size, NULL, 0);
    nat_heap_sync(heap);
    nat_lock_give(NAT_LOCK_HEAP);
    return payload;
}
