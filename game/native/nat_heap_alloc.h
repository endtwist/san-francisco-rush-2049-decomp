/*
 * nat_heap_alloc.h -- the game's allocator (memory/heap_alloc.c: heap_alloc under the heap lock, h NULL: the default heap) with the payload as the
 * game code uses it:
 *   heap_alloc_payload(h, size)        the payload's arena bytes
 *   heap_alloc_record(h, sid, size)    the payload as the records of struct `sid` that fill it, the first one returned (nat_heap_alloc_table)
 */
#ifndef NAT_HEAP_ALLOC_H
#define NAT_HEAP_ALLOC_H
#include "native/types.h"
#include "native/nat_heap.h"

void *pp_heap_alloc(Heap *heap, u32 size);
static inline void *heap_alloc_payload(Heap *h, u32 size)
{
    return pp_heap_alloc(h, size);
}
static inline void *heap_alloc_record(Heap *h, s32 sid, u32 size)
{
    return nat_heap_table_at(pp_heap_alloc(h, size), sid, size);   /* heap_alloc is called from the caller's code, as the original calls it */
}

#endif
