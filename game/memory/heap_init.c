/*
 * heap_init — sets up a heap header and its single free block.
 *
 * Expects the heap's end address to be filled in already. Writes the header magic
 * NAT_HEAP_MAGIC, a null next heap, and puts the first block at the first 32-byte boundary after
 * the header, spanning to the end as one free block. Sets the last block, the handle limit (the
 * third argument) and the first handle table's count (the second argument). When count is above 0
 * it allocates the slot array (count * 4 bytes, tag 1) and zeroes it; otherwise the slot pointer
 * is null.
 *
 * ROM: 0x800E7B44 (232 bytes)
 */
#include "native/types.h"
#include "native/nat_heap.h"

void heap_init(Heap *heap, u16 count, u16 a);

Block *heap_block_new(u32 n64, Block *next, Block *prev, u32 size, int used, void *owner, s32 tag);   /* heap_block_alloc.c */
void *heap_block_alloc(Heap *heap, u32 size, void *owner, s32 tag);   /* heap_block_alloc.c */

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
        void *slots = heap_block_alloc(heap, (u32)count * 4, NULL, 1);
        u32 slot_n64 = nat_map_n64(slots);
        u32 i;

        heap->tbl_slots = slots;
        for (i = 0; i < (u32)count; i++)
            nat_poke_u32(slot_n64 + 4 * i, 0);
    } else {
        heap->tbl_slots = NULL;
    }
}
