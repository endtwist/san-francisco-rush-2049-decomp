/*
 * heap_init — sets up a heap header and its single free block.
 *
 * Expects the heap's end address to be filled in already. Writes the header magic
 * NAT_HEAP_MAGIC, a null next heap, and puts the first block at the first 32-byte boundary after
 * the header, spanning to the end as one free block. Sets the last block, the handle limit (the
 * third argument) and the first handle table's count (the second argument). When count is above 0
 * it allocates the table's slot array (count slots of 4 bytes, tag 1), every slot free; otherwise
 * the slot pointer is null. heap_slot_array_new makes a slot array (heap_handle_alloc makes the
 * arrays of the later tables with it).
 *
 * ROM: 0x800E7B44 (232 bytes)
 */
#include "native/types.h"
#include "native/nat_heap.h"

void heap_init(Heap *heap, u16 count, u16 a);
HandleSlotArray *heap_slot_array_new(Heap *heap, u32 count);

Block *heap_block_new(Heap *heap, u32 pos, Block *next, Block *prev, u32 size, int used, void *owner, s32 tag);   /* heap_block_alloc.c */
Block *heap_block_take(Heap *heap, u32 size, void *owner, s32 tag);   /* heap_block_alloc.c */

/* A slot array of `count` free slots: a block of count * 4 bytes, tag 1, without an owner (the original zeroes its words; the new record is zeroed). */
HandleSlotArray *heap_slot_array_new(Heap *heap, u32 count)
{
    if (count > sizeof(HandleSlotArray) / sizeof(HandleSlot))
        pp_fault("heap_slot_array_new: more handle slots than a HandleSlotArray holds", count);
    return (HandleSlotArray *)nat_heap_block_record(heap_block_take(heap, count * 4, NULL, 1), NAT_SID_HandleSlotArray, count * 4);
}

void heap_init(Heap *heap, u16 count, u16 a)
{
    /* the first block: at the first 32-byte boundary of the original's memory 67 bytes or more behind the header (its 36 bytes and the block's 32) */
    u32 first = nat_heap_pos_of(heap, heap_payload_align(nat_heap_place(heap, 0), 67, 31));
    Block *b;
    heap->magic = NAT_HEAP_MAGIC;
    heap->next = NULL;
    b = heap_block_new(heap, first, NULL, NULL, nat_heap_end_pos(heap) - first - 32, 0, NULL, 0);
    heap->first = b;
    heap->last = b;
    heap->tbl_count = count;
    heap->max_handles = a;
    heap->tbl_next = NULL;
    heap->tbl_slots = count > 0 ? heap_slot_array_new(heap, count) : NULL;
    nat_heap_sync(heap);
}
