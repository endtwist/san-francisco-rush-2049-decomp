/*
 * heap_alloc_top — allocates from the top (high-address end) of a heap.
 *
 * Like heap_alloc but scans backwards from the last block for the first free block that is
 * large enough, and takes the high end of it: the new used block (owner 0, tag 0) is carved from
 * the tail, leaving the rest free, unless less than 64 bytes would remain, in which case the
 * whole block is used. The size is rounded up to 32 and the heap lock is held. A NULL heap
 * selects the default heap. Returns the payload address. The walk from the last block and the
 * carve are nat_heap_alloc_top (game/native/nat_heap.c).
 *
 * ROM: 0x800CC3C0 (332 bytes)
 */
#include "native/types.h"
#include "native/nat_heap.h"
#include "native/nat_lock_ids.h"

u32 pp_heap_alloc_top(Heap *heap, u32 size);

u32 pp_heap_alloc_top(Heap *heap, u32 size)
{
    u32 payload;

    nat_lock_take(NAT_LOCK_HEAP);
    payload = nat_heap_alloc_top(heap, size);
    nat_lock_give(NAT_LOCK_HEAP);
    return payload;
}
