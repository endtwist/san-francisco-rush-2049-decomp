/*
 * nat_heap_alloc.h -- the game's allocator (memory/heap_alloc.c: heap_alloc under the heap lock, h NULL: the default heap) with the payload as the
 * game code uses it:
 *   heap_alloc_payload(h, size)        the native pointer of the payload's place (the bytes are the residue's, or a loader's object over them)
 *   heap_alloc_record(h, sid, size)    the payload as the record of struct `sid` that starts it (the record of a table's first entry: nat_table.h)
 */
#ifndef NAT_HEAP_ALLOC_H
#define NAT_HEAP_ALLOC_H
#include "native/types.h"
#include "native/nat.h"

void *pp_heap_alloc(Heap *heap, u32 size);
static inline void *heap_alloc_payload(Heap *h, u32 size)
{
    return pp_heap_alloc(h, size);
}
static inline void *heap_alloc_record(Heap *h, s32 sid, u32 size)
{
    return nat_obj_at(sid, nat_map_n64(pp_heap_alloc(h, size)));
}

#endif
