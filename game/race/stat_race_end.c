/*
 * stat_race_end — end-of-race release of a car's model buffer.
 *
 * Frees the heap block that the car model slot `index` points at (the slot's data
 * buffer, car_model_slots[index], the table starting at index -3), with the ROM's
 * poison fill and its merge with the neighbouring free blocks, under the lock at
 * 0x80152770. The find and free steps are the ROM's heap routines (the same body
 * as heap_free.c, which is not called: the ROM runs its own copy, and the poison fill
 * is pp_heap_poison on the freed bytes), on the native Heap and Block records.
 *
 * Native: the buffer address is the slot's typed data pointer. The slot's pointer is
 * not cleared (the ROM did not clear it either: it only passes the address on).
 *
 * ROM: 0x800FE4AC (116 bytes)
 *
 * dc-direct: 0x80095EC0=game/memory/heap_poison.c
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_nb.h"

void pp_heap_poison(u32 *words, u32 size);   /* memory/heap_poison.c */

/* heap_poison @ 0x80095EC0 on the freed bytes at N64 address `address`: the filled words go back to the state */
static void poison_bytes(u32 address, u32 size)
{
    u32 n = size >> 2;
    u32 *words = (u32 *)calloc(n ? n : 1, 4);
    u32 i;

    pp_heap_poison(words, size);
    for (i = 0; i < n; i++)
        nb_put_u32(address + 4 * i, words[i]);
    free(words);
}


void stat_race_end(s32 index);

/* heap_find @ 0x80095F8C: the last heap on the chain whose [first block, end) holds addr */
static Heap *heap_find_in(const void *payload)
{
    u32 addr = nat_map_n64(payload);
    Heap *found = NULL;
    Heap *h;

    for (h = nat_heap_default(); h != NULL; h = h->next)
        if (addr >= nat_obj_n64(h->first) && addr < h->end)
            found = h;
    return found;
}

/* heap_block_find @ 0x80095EF4: the block of `heap` with the given tag whose payload holds addr (an address inside a handle
 * table's slot array is a handle: the payload address is the word in the slot); `payload` is the pointer the caller holds */
static Block *block_find(Heap *heap, const void *payload, s32 tag)
{
    u32 addr = nat_map_n64(payload);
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

/* heap_free @ 0x80095FD8 (the private copy of this file): free the block of the tag that holds `payload`, merging free neighbours */
static void heap_free_block(const void *payload, s32 tag)
{
    Heap *heap = heap_find_in(payload);
    Block *block = block_find(heap, payload, tag);
    Block *next;
    Block *prev;

    poison_bytes(nat_obj_n64(block) + 32, block->size);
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
            poison_bytes(header, 32);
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
            poison_bytes(header, 32);
        }
    }
}

void stat_race_end(s32 index)
{
    nat_heap_lock_take();
    heap_free_block(car_model_slots[nat_idx(index + 3, 32)].data, 0);
    nat_heap_lock_give();
}

PPRet pp_thunk_stat_race_end(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    stat_race_end((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_stat_race_end = { "stat_race_end", 0x800FE4ACu, "i", 'v', 32, pp_thunk_stat_race_end, 'g' };
