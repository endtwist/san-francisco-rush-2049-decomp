/*
 * heap_block_find -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The heap header is a native object made at its address (nat_heap_at: a Heap is no heap record type of the serializer), the payload the host pointer of
 * its address, the result the address of the block object.
 */
#include "native/types.h"
#include "native/nat_heap.h"

Block *heap_block_find(Heap *heap, const void *payload, s32 tag);

static PPRet dc_thunk_heap_block_find(const PPArg *a)
{
    PPRet r;
    Block *b;

    memset(&r, 0, sizeof r);
    b = heap_block_find(a[0].v.i ? nat_heap_at(a[0].v.i) : NULL, nat_map_host(a[1].v.i), (s32)a[2].v.i);
    r.i = b ? nat_obj_n64(b) : 0;
    return r;
}
const PPPortInfo dc_info_heap_block_find = { "heap_block_find", 0x80095EF4u, "iii", 'i', 32, dc_thunk_heap_block_find, 'g' };
