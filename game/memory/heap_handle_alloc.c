/*
 * heap_handle_alloc — allocates a block and returns a handle to it.
 *
 * Under the heap lock it finds the first free slot in the heap's chain of handle tables, creating
 * a new table (a HeapHandleTable record and a slot array of max_handles free slots, tag 1 blocks)
 * when all are full. It then allocates a block of the requested size with the slot as the block
 * owner and stores the payload in the slot. The return value is the slot (the handle), not the
 * payload. heap_free and heap_compact later clear or rewrite the slot when the block is freed or
 * moved. The block payload is not cleared. A NULL heap selects the default heap.
 *
 * The first handle table is the heap header's own members (tbl_count, tbl_slots, tbl_next); later
 * tables are HeapHandleTable records (12-byte heap blocks) chained by typed pointers. A table's
 * slots are a HandleSlotArray (nat_heap.h).
 *
 * ROM: 0x800974EC (416 bytes)
 */
#include "native/types.h"
#include "native/nat_heap.h"
#include "native/nat_lock_ids.h"

void *heap_block_alloc(Heap *heap, u32 size, void *owner, s32 tag);
Block *heap_block_take(Heap *heap, u32 size, void *owner, s32 tag);   /* heap_block_alloc.c */
HandleSlotArray *heap_slot_array_new(Heap *heap, u32 count);          /* heap_init.c */
HandleSlot *heap_handle_alloc(Heap *heap, u32 size);

/* A handle table is {count, slots, next}. `t` is NULL for the first table (the heap header's own members) or a later HeapHandleTable. */
static u32 table_count(const Heap *h, const HeapHandleTable *t)
{
    return t != NULL ? (u32)t->count : (u32)h->tbl_count;
}

static HandleSlotArray *table_slots(const Heap *h, const HeapHandleTable *t)
{
    return t != NULL ? t->slots : h->tbl_slots;
}

static HeapHandleTable *table_next(const Heap *h, const HeapHandleTable *t)
{
    return t != NULL ? t->next : h->tbl_next;
}

/* A table after the first: a 12-byte heap block of tag 1 holding the new slot array's description. */
static HeapHandleTable *table_new(Heap *h)
{
    HeapHandleTable *t = (HeapHandleTable *)nat_heap_block_record(heap_block_take(h, 12, NULL, 1), NAT_SID_HeapHandleTable, 12);

    t->count = h->max_handles;
    t->slots = heap_slot_array_new(h, h->max_handles);
    t->next = NULL;
    return t;
}

HandleSlot *heap_handle_alloc(Heap *heap, u32 size)
{
    Heap *h;
    HeapHandleTable *t = NULL;
    HandleSlot *slot = NULL;

    nat_lock_take(NAT_LOCK_HEAP);
    h = heap ? heap : nat_heap_default();
    if (h->tbl_slots == NULL) {
        h->tbl_count = h->max_handles;
        h->tbl_slots = heap_slot_array_new(h, h->max_handles);
        h->tbl_next = NULL;
    }
    while (slot == NULL) {
        HandleSlotArray *slots = table_slots(h, t);
        u32 count = table_count(h, t);
        u32 i;

        if (count > sizeof(HandleSlotArray) / sizeof(HandleSlot))
            pp_fault("heap_handle_alloc: a handle table of more slots than a HandleSlotArray holds", count);
        for (i = 0; i < count; i++) {
            if (slots->slot[i].payload == NULL) {
                slot = &slots->slot[i];
                break;
            }
        }
        if (slot != NULL)
            break;
        if (table_next(h, t) == NULL) {
            HeapHandleTable *added = table_new(h);

            if (t == NULL)
                h->tbl_next = added;
            else
                t->next = added;
        }
        t = table_next(h, t);
    }
    slot->payload = heap_block_alloc(h, size, slot, 0);
    nat_heap_sync(h);
    nat_lock_give(NAT_LOCK_HEAP);
    return slot;
}
