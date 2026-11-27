/*
 * heap_alloc_top — allocates from the top (high-address end) of a heap.
 *
 * Like heap_alloc but scans backwards from the last block for the first free block that is
 * large enough, and takes the high end of it: the new used block (owner 0, tag 0) is carved from
 * the tail, leaving the rest free, unless less than 64 bytes would remain, in which case the
 * whole block is used. The size is rounded up to 32 and the heap lock is held. A NULL heap
 * selects the default heap. Returns the payload (the host bytes of the block). The new block is
 * made by heap_block_new (heap_block_alloc.c), as the other heap files make theirs.
 *
 * ROM: 0x800CC3C0 (332 bytes)
 */
#include "native/types.h"
#include "native/nat_heap.h"
#include "native/nat_lock_ids.h"

void *pp_heap_alloc_top(Heap *heap, u32 size);
Block *heap_block_new(Heap *heap, u32 pos, Block *next, Block *prev, u32 size, int used, void *owner, s32 tag);   /* heap_block_alloc.c */

/* the first free block that fits, searched from the end, carved from its high end */
static Block *block_take_top(Heap *heap, u32 size)
{
    Block *b;
    u32 bs;

    size = (size + 31) & ~31u;
    for (b = heap->last; b != NULL; b = b->prev)
        if (!b->used && b->size >= size)
            break;
    if (b == NULL)
        pp_fault("heap_alloc_top: no free block large enough", size);
    bs = b->size;
    if (bs - size >= 64) {
        Block *n = heap_block_new(heap, b->pos + bs - size, b->next, b, size, 1, NULL, 0);
        if (n->next != NULL)
            n->next->prev = n;
        else
            heap->last = n;
        b->next = n;
        b->size = bs - size - 32;
        return n;
    }
    b->owner = NULL;
    b->used = 1;
    b->tag = 0;
    return b;
}

void *pp_heap_alloc_top(Heap *heap, u32 size)
{
    void *payload;

    nat_lock_take(NAT_LOCK_HEAP);
    heap = heap != NULL ? heap : nat_heap_default();
    payload = nat_heap_block_payload(block_take_top(heap, size));
    nat_heap_sync(heap);
    nat_lock_give(NAT_LOCK_HEAP);
    return payload;
}
