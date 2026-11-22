/*
 * heap_init — sets up a heap header and its single free block.
 *
 * Expects heap+16 (the end address) to be filled in already. Writes the header
 * magic 0xFEDCBA98, a null next heap, and puts the first block at
 * (heap + 67) & ~31 (the first 32-byte boundary after the header), spanning to
 * the end as one free block (size = end - first - 32). Sets the last block, the
 * handle limit (+20, the third argument) and the first handle table's count
 * (the second argument). When count is above 0 it allocates the slot array
 * (count * 4 bytes, tag 1) and zeroes it; otherwise the slot pointer is null.
 * The file includes a private copy of heap_block_alloc.
 *
 * ROM: 0x800E7B44 (232 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_heap.h"
#include "rom_calls.h"
#include "native/nat.h"
#undef heap_free     /* rom_calls.h names the registry calls; these files define the functions */
#undef heap_block_find
#undef heap_block_alloc
#undef heap_alloc_at
#undef heap_init

void heap_init(Heap *heap, u16 count, u16 a);

Block *heap_block_new(u32 n64, Block *next, Block *prev, u32 size, int used, void *owner, s32 tag);   /* heap_block_alloc.c */
u32 heap_block_alloc(Heap *heap, u32 size, void *owner, s32 tag);   /* heap_block_alloc.c */

/* heap_init @ 0x800E7B44: the header at `heap` (its end address already set by the caller): one free block from the first
 * 32-byte boundary after the header, and the first handle table of `count` slots (allocated from the heap itself). */
void heap_init(Heap *heap, u16 count, u16 a)
{
    u32 base = nat_obj_n64(heap);
    u32 first = (base + 67) & ~31u;
    Block *b;
    heap->magic = NAT_HEAP_MAGIC;
    heap->next = NULL;
    b = heap_block_new(first, NULL, NULL, heap->end - first - 32, 0, NULL, 0);
    heap->first = b;
    heap->last = b;
    heap->tbl_count = count;
    heap->max_handles = a;
    heap->tbl_next = NULL;
    if (count > 0) {
        u32 slots = heap_block_alloc(heap, (u32)count * 4, NULL, 1);
        heap->tbl_slots = nat_map_host(slots);
        rom_memset(slots, 0, count * 4);
    } else {
        heap->tbl_slots = NULL;
    }
}

PPRet pp_thunk_heap_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    heap_init((Heap *)nat_obj_at(NAT_SID_Heap, a[0].v.i), (u16)a[1].v.i, (u16)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_heap_init = { "heap_init", 0x800E7B44u, "iii", 'v', 32, pp_thunk_heap_init, 'g' };
