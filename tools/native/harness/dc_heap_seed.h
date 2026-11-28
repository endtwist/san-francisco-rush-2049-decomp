/*
 * dc_heap_seed.h -- heap metadata that a native function reads and the original never did (`dc-include: "dc_heap_seed.h"` and a `dc-pre:` statement in
 * tools/native/dc_headers.tsv).
 *
 * res_load and res_slot_fixup ask the heap how long the block of the resource is (the loaders fill and forget exactly that block); the original wrote and
 * relocated the data without knowing it, so a recorded case holds no size word of that block (often no block at all). The size is the one fact
 * the native code needs and the recording cannot give: dc_heap_block_seed makes the heap of the model know the block of `payload` with at least `size`
 * bytes. The words it adds go through dc_seed_word (dc_main.c): into the native state and the image the stray check compares with; a word the recording holds
 * is left as recorded, and nothing is left out of any comparison. A recorded heap that already has the block with a size >= `size` is not touched.
 */
#ifndef DC_HEAP_SEED_H
#define DC_HEAP_SEED_H
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include "native/nat_heap.h"
#include "nat_view.h"
#include "nat_nb.h"
#include "core.h"
#include <stdlib.h>

int dc_seed_word(u32 n64, u32 v);       /* dc_main.c */

/* the resources folder the loaders read ($RUSH_RESOURCES), opened once: the native fill reads the extracted files where the original read the cartridge */
static void dc_resources_open(void)
{
    if (!gc_res_is_open())
        gc_res_open(getenv("RUSH_RESOURCES") != NULL ? getenv("RUSH_RESOURCES") : ".");
}

/* the original's address of the data of resource slot `slot` (0: no such slot or no data): the destination of res_load, the block res_slot_fixup works
 * on; through the handle word when the slot has a sub-type (res_load.c) */
static u32 dc_res_slot_payload(u32 slot)
{
    u32 data;

    if (slot >= 64u || res_slots[slot].data == NULL || res_slots[slot].data == NAT_PTR_NONE)
        return 0;
    data = nat_map_n64(res_slots[slot].data);
    return res_slots[slot].sub != 0 ? nat_peek_u32(data) : data;
}

void dc_native_heaps_seeded(void);      /* state_native.c: the heaps of the seeded words */
void dc_native_heap_block_seeded(u32 header);   /* state_native.c: the Block record of a seeded header of the default heap */

#define DC_DEFAULT_HEAP_WORD_ 0x801527C8u   /* heap.default_heap */
static u32 dc_heap_seed_header;      /* the header of the heap dc_heap_block_seed makes when the case holds none (0: 0x807F0000) */
static void dc_heap_block_seed(u32 payload, u32 size)
{
    if (payload == 0 || payload == 0xFFFFFFFFu)
        return;
    Heap *heap = nat_heap_default();

    if (heap != NULL) {
        void *place = nat_map_host(payload);
        Block *block = nat_heap_is_place(place) ? nat_heap_block_find(heap, place, 0) : NULL;
        if (block != NULL && block->next != NULL && !nat_is_token(block->next) && block->next->pos > block->pos + 32u
            && block->next->pos - block->pos - 32u < size)
            size = block->next->pos - block->pos - 32u;              /* the case holds the next header: the blocks are contiguous, the payload ends there
                                                                      * (a longer size reached over that header and ended its Block record) */
        if (block != NULL && block->size < size)
            dc_seed_word(heap->origin + block->pos + 12u, size);     /* Block.size */
        if (block != NULL || heap->first != NULL)
            return;                                               /* a recorded chain without a block for the payload: nothing to add */
        if (payload - 32u < heap->origin + 36u || payload + size > heap->end)
            return;
        dc_seed_word(payload - 32u + 0, NAT_HEAP_MAGIC);          /* a case that read no block of the heap: the payload's block is its one block */
        dc_seed_word(payload - 32u + 4, 0);
        dc_seed_word(payload - 32u + 8, 0);
        dc_seed_word(payload - 32u + 12, size);
        dc_seed_word(payload - 32u + 16, 0);
        dc_seed_word(payload - 32u + 20, 0x01000000u);
        dc_native_heap_block_seeded(payload - 32u);               /* its Block record */
        dc_seed_word(heap->origin + 8u, payload - 32u);           /* Heap.first, Heap.last */
        dc_seed_word(heap->origin + 12u, payload - 32u);
        return;
    }
    {
        u32 header = dc_heap_seed_header != 0 ? dc_heap_seed_header : 0x807F0000u, first = payload - 32u;

        dc_seed_word(first + 0, NAT_HEAP_MAGIC);                  /* the block of the payload: magic, next, prev, size, owner, used / tag / lock */
        dc_seed_word(first + 4, 0);
        dc_seed_word(first + 8, 0);
        dc_seed_word(first + 12, size);
        dc_seed_word(first + 16, 0);
        dc_seed_word(first + 20, 0x01000000u);
        dc_seed_word(header + 0, NAT_HEAP_MAGIC);                 /* the heap: magic, next, first, last, end, handle table */
        dc_seed_word(header + 4, 0);
        dc_seed_word(header + 8, first);
        dc_seed_word(header + 12, first);
        dc_seed_word(header + 16, payload + size);
        dc_seed_word(header + 20, 0);
        dc_seed_word(header + 24, 0);
        dc_seed_word(header + 28, 0);
        dc_seed_word(header + 32, 0);
        dc_seed_word(DC_DEFAULT_HEAP_WORD_, header);              /* heap.default_heap */
        dc_native_heaps_seeded();                                 /* the heap and its block from those words, the pointers into it again */
    }
}

/* pak_block_verify with `both` set sums the deflated stream behind the ghost header, and the native code bounds that stream by the header's heap block
 * (ghost_stream: nat_heap_block_size); the original summed `bytes` bytes behind the header without asking, so a recorded case holds no heap of the block.
 * The block is the header (88 bytes) and its stream: the payload the slot's entry names (slot->entry, entry->ghost (+0x28), handle->header), seeded
 * as the one block of a heap whose header lies right below it (the block is low in RDRAM, below the 0x807F0000 of a resource seed). */
static void dc_ghost_block_seed(u32 slot, s32 both)
{
    u32 entry, handle, header;

    if (both == 0 || slot == 0 || (entry = nat_peek_u32(slot)) == 0 || (handle = nat_peek_u32(entry + 0x28u)) == 0 || (header = nat_peek_u32(handle)) == 0)
        return;
    dc_heap_seed_header = header - 32u - 36u;
    dc_heap_block_seed(header, 88u + nat_peek_u32(header + 0x3Cu));
    dc_heap_seed_header = 0;
}

/* The request array of the running DMA list (pi_list.requests) is a table of typed records the callers of dma_list_start own (PiRequest: the length, the
 * source word and the destination pointer); in a recorded case it is words of a heap block whose header the case does not hold. The pre-statement makes
 * the list's `count` requests the PiRequest records at the array's address (nat_obj_array_at: the model's arraycount row pi_list.requests, pi_list.count): their members are
 * imported from the words (the destination a pointer into the live memory view), and the export writes them back. */
static void dc_pi_requests_view(void)
{
    u32 count = pi_list.count;

    if (pi_list.requests == NULL || pi_list.requests == NAT_PTR_NONE || count == 0 || nat_obj_n64(pi_list.requests) != 0)
        return;
    pi_list.requests = (PiRequest *)nat_obj_array_at(NAT_SID_PiRequest, nat_map_n64(pi_list.requests));
}
#endif
