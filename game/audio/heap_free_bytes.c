/*
 * heap_free_bytes — returns the total free bytes of a heap.
 *
 * Under the heap lock it adds up the sizes of every block of the heap whose used flag is 0 and returns the sum; an argument of 0 selects the
 * default heap.
 *
 * ROM: 0x800BAF98 (148 bytes)
 */
#include "native/types.h"
#include "native/nat_host.h"

u32 pp_heap_free_bytes(u32 heap)
{
    Heap *h = heap != 0 ? nat_heap_at(heap) : nat_heap_default();
    u32 sum = 0;

    nat_heap_lock_take();
    for (Block *block = h->first; block != NULL; block = block->next) {
        if (block->used == 0)
            sum += block->size;
    }
    nat_heap_lock_give();
    return sum;
}
