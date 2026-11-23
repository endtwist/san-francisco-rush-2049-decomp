/*
 * heap_handle_alloc — allocates a block and returns a handle to it.
 *
 * Under the heap lock it finds the first zero slot in the heap's chain of
 * handle tables, creating and zeroing a new table (count and slot array, tag 1
 * blocks) when all are full. It then allocates a block of the requested size
 * with the slot's address as the block owner and stores the payload address
 * in the slot. The return value is the slot address (the handle), not the
 * payload. heap_free and heap_compact later clear or rewrite the slot when the
 * block is freed or moved. The block payload is not cleared. A heap argument of
 * 0 selects the default heap at 0x801527C8. The file also holds private copies
 * of heap_resolve_arg and heap_block_alloc.
 *
 * ROM: 0x800974EC (416 bytes)
 * ROM: none (C helper)  heap_resolve_arg
 *
 * Native: the heap is the Heap object (NULL: the default heap); the first handle table is the heap header's own members
 * (tbl_count, tbl_slots, tbl_next), later tables are HeapHandleTable records (12-byte heap blocks) chained by typed pointers; the
 * slot arrays are heap blocks whose words are read and written as N64 words (nat_peek_u32 / nat_poke_u32) like heap_block_find does. The first-fit allocation is heap_block_alloc (heap_block_alloc.c).
 * The returned handle is the slot's N64 address, the value the game's callers keep.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_heap.h"
#include "native/nat_lock_ids.h"
#include "native/nat.h"

void *heap_block_alloc(Heap *heap, u32 size, void *owner, s32 tag);
u32 pp_heap_handle_alloc(Heap *heap, u32 size);

/* A handle table is {count, slots, next}. `t` is NULL for the first table (the heap header's own members) or a later HeapHandleTable. */
static u32 table_count(const Heap *h, const HeapHandleTable *t)
{
    return t != NULL ? t->count : (u32)h->tbl_count;
}

static void *table_slots(const Heap *h, const HeapHandleTable *t)
{
    return t != NULL ? t->slots : h->tbl_slots;
}

static HeapHandleTable *table_next(const Heap *h, const HeapHandleTable *t)
{
    return t != NULL ? t->next : h->tbl_next;
}

/* A new slot array of max_handles zeroed words, in a heap block of tag 1: the array's payload. */
static void *slots_new(Heap *h)
{
    void *slots = heap_block_alloc(h, (u32)(h->max_handles * 4), NULL, 1);
    u32 first = nat_map_n64(slots);
    u32 i;

    for (i = 0; i < (u32)h->max_handles; i++)
        nat_poke_u32(first + 4 * i, 0);
    return slots;
}

/* A table after the first: a 12-byte heap block of tag 1 holding the new slot array's description. */
static HeapHandleTable *table_new(Heap *h)
{
    void *block = heap_block_alloc(h, 12, NULL, 1);
    HeapHandleTable *t = (HeapHandleTable *)nat_obj_new(NAT_SID_HeapHandleTable, nat_map_n64(block));

    t->count = h->max_handles;
    t->slots = slots_new(h);
    t->next = NULL;
    return t;
}

/* heap_handle_alloc @ 0x800974EC: the address of the first free handle slot, now holding the payload of a new block of `size` bytes
 * whose owner is that slot. A table is added when every slot of every table is taken. */
u32 pp_heap_handle_alloc(Heap *heap, u32 size)
{
    Heap *h;
    HeapHandleTable *t = NULL;
    u32 slot;
    u32 i;
    u32 count;

    nat_lock_take(NAT_LOCK_HEAP);
    h = heap ? heap : nat_heap_default();
    if (h->tbl_slots == NULL) {
        h->tbl_count = h->max_handles;
        h->tbl_slots = slots_new(h);
        h->tbl_next = NULL;
    }
    for (;;) {
        slot = nat_map_n64(table_slots(h, t));
        count = table_count(h, t);
        for (i = 0; i < count; i++, slot += 4u) {
            if (nat_peek_u32(slot) == 0)
                break;
        }
        if (i < count)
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
    nat_poke_u32(slot, nat_map_n64(heap_block_alloc(h, size, nat_map_host(slot), 0)));
    nat_lock_give(NAT_LOCK_HEAP);
    return slot;
}

PPRet pp_thunk_heap_handle_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_heap_handle_alloc(a[0].v.i ? nat_heap_at(a[0].v.i) : NULL, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_heap_handle_alloc = { "heap_handle_alloc", 0x800974ECu, "ii", 'i', 32, pp_thunk_heap_handle_alloc, 'g' };
