/*
 * heap_block_find — finds the heap block that holds an address.
 *
 * If the pointer lies inside one of the heap's handle-table slot arrays it is replaced by the
 * payload stored in that slot. It then walks the heap's blocks and returns the first one whose
 * tag equals `tag` and that contains the payload. Returns NULL when the walk ends without a
 * match (nat_heap_block_find; the first handle table is the heap header's own, later tables are
 * HeapHandleTable records).
 *
 * ROM: 0x80095EF4 (152 bytes)
 */
#include "native/types.h"
#include "native/nat_heap.h"

Block *heap_block_find(Heap *heap, const void *payload, s32 tag);

Block *heap_block_find(Heap *heap, const void *payload, s32 tag)
{
    return nat_heap_block_find(heap, payload, tag);
}
