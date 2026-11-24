/*
 * heap_alloc — allocates a block from a heap under the heap lock.
 *
 * Takes the heap lock, runs the first-fit allocator with owner 0 and tag 0, releases the lock
 * and returns the payload address. A NULL heap selects the default heap.
 *
 * The heap is the Heap object; the first-fit walk and the split of the block are nat_heap_alloc
 * (game/native/nat_heap.c). The payload address is returned as the game's allocator gives it
 * (the blocks of the state model are fixed by address).
 *
 * ROM: 0x80097470 (124 bytes)
 */
#include "native/types.h"
#include "native/nat_heap.h"
#include "native/nat_lock_ids.h"

u32 pp_heap_alloc(Heap *heap, u32 size);

u32 pp_heap_alloc(Heap *heap, u32 size)
{
    u32 payload;

    nat_lock_take(NAT_LOCK_HEAP);
    payload = nat_heap_alloc(heap, size);
    nat_lock_give(NAT_LOCK_HEAP);
    return payload;
}
