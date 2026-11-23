/*
 * heap_block_find — finds the heap block that holds an address.
 *
 * If addr lies inside one of the heap's handle-table slot arrays (the chain
 * starting at heap+24), it is replaced by the payload address stored in that
 * slot. It then walks the heap's blocks and returns the first one whose tag
 * byte equals tag and that contains the address (block <= addr < next block).
 * Returns 0 when the walk ends without a match.
 *
 * ROM: 0x80095EF4 (152 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_heap.h"
#include "native/nat.h"

Block *heap_block_find(Heap *heap, const void *payload, s32 tag);

/* heap_block_find @ 0x80095EF4: the block of `heap` with the given tag whose payload holds the pointer (nat_heap_block_find: the first handle
 * table is the heap header's own (count, slots); later tables are 12-byte blocks read as N64 words). A pointer inside a table's slot array is a
 * handle: the payload is the word in the slot. */
Block *heap_block_find(Heap *heap, const void *payload, s32 tag)
{
    return nat_heap_block_find(heap, payload, tag);
}

PPRet pp_thunk_heap_block_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    Block *b = heap_block_find(nat_heap_at(a[0].v.i), nat_map_host(a[1].v.i), (s32)a[2].v.i);
    r.i = b ? nat_obj_n64(b) : 0;
    return r;
}
const PPPortInfo pp_info_heap_block_find = { "heap_block_find", 0x80095EF4u, "iii", 'i', 32, pp_thunk_heap_block_find, 'g' };
