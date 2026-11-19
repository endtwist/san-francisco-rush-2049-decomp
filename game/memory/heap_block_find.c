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
#include "native/nat.h"
#include "native/nat_heap.h"
#include "rom_calls.h"
#undef heap_free     /* rom_calls.h names the registry calls; these files define the functions */
#undef heap_block_find
#undef heap_block_alloc
#undef heap_alloc_at
#undef heap_init

Block *heap_block_find(Heap *heap, u32 addr, s32 tag);

/* heap_block_find @ 0x80095EF4: the block of `heap` with the given tag whose payload holds addr. The first handle table is the
 * heap header's own (count, slots); later tables are not modelled and are read as N64 words (3 words: count, slots, next). An
 * addr inside a table's slot array is a handle: the payload address is the word in the slot. */
Block *heap_block_find(Heap *heap, u32 addr, s32 tag)
{
    u32 count = (u32)heap->tbl_count;
    u32 slots = heap->tbl_slots ? nat_map_n64(heap->tbl_slots) : 0;
    u32 next = heap->tbl_next ? nat_map_n64(heap->tbl_next) : 0;
    Block *b;
    for (;;) {
        if (slots == 0)
            break;
        if (addr >= slots && addr < slots + count * 4u) {
            addr = nat_peek_u32(addr);
            break;
        }
        if (next == 0)
            break;
        count = nat_peek_u32(next);
        slots = nat_peek_u32(next + 4);
        next = nat_peek_u32(next + 8);
    }
    for (b = heap->first; b != NULL; b = b->next) {
        if (tag == b->tag && addr >= nat_obj_n64(b) && (b->next == NULL || addr < nat_obj_n64(b->next)))
            break;
    }
    return b;
}

PPRet pp_thunk_heap_block_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    Block *b = heap_block_find(nat_heap_at(a[0].v.i), a[1].v.i, (s32)a[2].v.i);
    r.i = b ? nat_obj_n64(b) : 0;
    return r;
}
const PPPortInfo pp_info_heap_block_find = { "heap_block_find", 0x80095EF4u, "iii", 'i', 32, pp_thunk_heap_block_find, 'g' };
