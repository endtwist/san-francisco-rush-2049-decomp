/*
 * stat_race_end — end-of-race release of a car's model buffer.
 *
 * Frees the heap block that the car model slot `index` points at (the slot's data
 * buffer, car_model_slots[index], the table starting at index -3), with the ROM's
 * poison fill and its merge with the neighbouring free blocks, under the lock at
 * 0x80152770. The find and free steps are the ROM's heap routines (the same body
 * as heap_free.c, which is not called: the ROM runs its own copy, and the poison fill
 * stays a call to heap_poison), on the native Heap and Block records.
 *
 * Native: the buffer address is the slot's typed data pointer. The slot's pointer is
 * not cleared (the ROM did not clear it either: it only passes the address on).
 *
 * ROM: 0x800FE4AC (116 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_heap.h"
#include "rom_calls.h"

#undef stat_race_end /* rom_calls.h: the registry call macro of this function */

void stat_race_end(s32 index);

/* heap_find @ 0x80095F8C: the last heap on the chain whose [first block, end) holds addr */
static Heap *heap_find_in(u32 addr)
{
    Heap *found = NULL;
    Heap *h;

    for (h = nat_heap_default(); h != NULL; h = h->next)
        if (addr >= nat_obj_n64(h->first) && addr < h->end)
            found = h;
    return found;
}

/* heap_block_find @ 0x80095EF4: the block of `heap` with the given tag whose payload holds addr (an address inside a handle
 * table's slot array is a handle: the payload address is the word in the slot) */
static Block *block_find(Heap *heap, u32 addr, s32 tag)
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

/* heap_free @ 0x80095FD8 (the private copy of this file): free the block of the tag that holds `address`, merging free neighbours */
static void heap_free_block(u32 address, s32 tag)
{
    Heap *heap = heap_find_in(address);
    Block *block = block_find(heap, address, tag);
    Block *next;
    Block *prev;

    heap_poison(nat_obj_n64(block) + 32, block->size);
    if (block->owner != NULL)
        nat_poke_u32(nat_map_n64(block->owner), 0);     /* the handle slot that held the payload address */
    next = block->next;
    if (next != NULL && !next->used) {
        block->next = next->next;
        if (block->next != NULL)
            block->next->prev = block;
        else
            heap->last = block;
        block->size += next->size + 32;
        {
            u32 header = nat_obj_n64(next);
            nat_obj_free(next);           /* the header is no object any more: the poison below is bytes of the image */
            heap_poison(header, 32);
        }
    }
    prev = block->prev;
    block->owner = NULL;
    block->used = 0;
    block->tag = 0;
    block->lock = 0;
    if (prev != NULL && !prev->used) {
        prev->next = block->next;
        if (prev->next != NULL)
            prev->next->prev = prev;
        else
            heap->last = prev;
        prev->size += block->size + 32;
        {
            u32 header = nat_obj_n64(block);
            nat_obj_free(block);
            heap_poison(header, 32);
        }
    }
}

void stat_race_end(s32 index)
{
    u32 address = nat_map_n64(car_model_slots[nat_idx(index + 3, 32)].data);

    rom_osRecvMesg(0x80152770u, 0, 1);
    heap_free_block(address, 0);
    rom_osSendMesg(0x80152770u, 0, 0);
}

PPRet pp_thunk_stat_race_end(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    stat_race_end((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_stat_race_end = { "stat_race_end", 0x800FE4ACu, "i", 'v', 32, pp_thunk_stat_race_end, 'g' };
