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

void heap_free(void *payload, s32 tag);

Heap *pp_heap_find(const void *payload);   /* heap_find.c */
Block *heap_block_find(Heap *heap, const void *payload, s32 tag);   /* heap_block_find.c */
void heap_poison_range(void *bytes, u32 size);   /* heap_poison.c */

/* heap_free @ 0x80095FD8: free the block of the tag that holds `payload` and merge it with free neighbours. The poison fill of the
 * freed bytes is heap_poison_range: the bytes of a freed payload are not state beyond the words members hold. */
void heap_free(void *payload, s32 tag)
{
    Heap *heap = pp_heap_find(payload);
    Block *block = heap_block_find(heap, payload, tag);
    Block *next;
    Block *prev;
    heap_poison_range(nat_heap_block_payload(block), block->size);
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
            heap_poison_range(nat_map_host(header), 32);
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
            heap_poison_range(nat_map_host(header), 32);
        }
    }
}

PPRet pp_thunk_heap_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    heap_free(nat_map_host(a[0].v.i), (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_heap_free = { "heap_free", 0x80095FD8u, "ii", 'v', 32, pp_thunk_heap_free, 'g' };
