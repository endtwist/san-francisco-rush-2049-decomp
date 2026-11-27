/*
 * heap_block_use_count_adjust — raises or lowers the use count of a heap block.
 *
 * Under the heap lock it finds the heap containing the payload (heap_find) and its tag-0 block (heap_block_find). If the block's owner is set
 * nothing changes. Otherwise the block's lock count is decremented when the second argument is non-zero (stopping at 0) and incremented
 * otherwise (stopping at 255).
 *
 * heap_find and heap_block_find are the native heap's (nat_heap.h): a heap is a Heap object and its blocks are Block objects chained by
 * pointers; the argument is the payload pointer.
 *
 * ROM: 0x800962D4 (184 bytes)
 * ROM: 0x80095F8C (76 bytes)  heap_find
 * ROM: 0x80095EF4 (152 bytes)  heap_block_find
 */
#include "native/types.h"
#include "native/nat_host.h"

void heap_block_use_count_adjust(void *payload, s32 decrement)
{
    nat_heap_lock_take();
    Heap *owner = nat_heap_find(payload);
    Block *block = nat_heap_block_find(owner, payload, 0);
    if (block->owner != NULL) {
        nat_heap_lock_give();
        return;
    }
    if (decrement) {
        if (block->lock > 0)
            block->lock--;
    } else {
        if (block->lock < 255)
            block->lock++;
    }
    nat_heap_block_sync(block);
    nat_heap_lock_give();
}
