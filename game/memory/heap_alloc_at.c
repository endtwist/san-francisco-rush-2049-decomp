/*
 * heap_alloc_at — claims a heap block at a fixed address.
 *
 * Under the heap lock it finds the heap that contains `at` and the block that holds it, writes
 * a new used block header 32 bytes in front of `at` (owner 0, tag 0) and returns the payload
 * (`at`). A gap in front of the new block of 64 bytes or more stays behind as a free block; a
 * smaller gap is added to the preceding block. Space after the new block is split off as a free
 * block when at least 64 bytes remain. The size is rounded up to 32. The overlay loader uses it
 * to reserve an overlay's load area. The walk and the split are nat_heap_alloc_at (native/nat_heap.c),
 * which places the blocks of the heap model.
 *
 * ROM: 0x800A0FDC (520 bytes)
 */
#include "native/types.h"
#include "native/nat_host.h"
#include "native/nat_heap.h"

void *heap_alloc_at(void *at, u32 size);

void *heap_alloc_at(void *at, u32 size)
{
    void *result;

    nat_heap_lock_take();
    result = nat_heap_alloc_at(at, size);
    nat_heap_lock_give();
    return result;
}
