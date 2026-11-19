/*
 * heap_free — frees a heap block and merges it with free neighbours.
 *
 * Finds the heap (heap_find) and block (heap_block_find with the given tag) for
 * the address, fills the payload with the 0x7FFF0BAD pattern (heap_poison),
 * and clears the owner's handle slot if the block has one. If the next block is
 * free it is absorbed (its header is poisoned too); the block is then marked
 * free (used, tag and lock cleared) and, if the previous block is free, merged
 * into it. It does not take the heap lock; heap_free_locked does. The file
 * includes private copies of heap_find and heap_block_find.
 *
 * ROM: 0x80095FD8 (244 bytes)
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

void heap_free(u32 address, s32 tag);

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

/* heap_block_find @ 0x80095EF4: the block of `heap` with the given tag whose payload holds addr. The first handle table is the
 * heap header's own (count, slots); later tables are not modelled and are read as N64 words (3 words: count, slots, next). An
 * addr inside a table's slot array is a handle: the payload address is the word in the slot. */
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

/* heap_free @ 0x80095FD8: free the block of the tag that holds `address` and merge it with free neighbours. The poison fill of
 * the freed bytes stays a call (heap_poison): the bytes of a freed payload are not state. */
void heap_free(u32 address, s32 tag)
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

PPRet pp_thunk_heap_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    heap_free(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_heap_free = { "heap_free", 0x80095FD8u, "ii", 'v', 32, pp_thunk_heap_free, 'g' };
