/*
 * heap_free — frees a heap block and merges it with free neighbours.
 *
 * Finds the heap (heap_find) and block (heap_block_find with the given tag)
 * for the payload, fills the payload with the poison pattern (heap_poison_range),
 * and clears the owner's handle slot if the block has one. If the next block is
 * free it is absorbed (its header is poisoned too); the block is then marked free
 * (used, tag and lock cleared) and, if the previous block is free, merged
 * into it. It does not take the heap lock; heap_free_locked does. Before the poison fill the payload
 * is released (nat_heap_payload_release: the free hooks run and the records made over the
 * payload's bytes end), so the poison is written to the arena bytes, as the original writes it, and a
 * record made there later is a new one. The headers are written into the arena at the end (nat_heap_sync). The file includes private copies of heap_find and
 * heap_block_find.
 *
 * ROM: 0x80095FD8 (244 bytes)
 */
#include "native/types.h"
#include "native/nat_heap.h"

void heap_free(void *payload, s32 tag);

Heap *pp_heap_find(const void *payload);   /* heap_find.c */
Block *heap_block_find(Heap *heap, const void *payload, s32 tag);   /* heap_block_find.c */
void heap_poison_range(Heap *h, u32 pos, u32 size);   /* heap_poison.c */

void heap_free(void *payload, s32 tag)
{
    Heap *heap = pp_heap_find(payload);
    Block *block = heap_block_find(heap, payload, tag);
    Block *next;
    Block *prev;
    nat_heap_block_release(block);   /* the records made over the payload end with the block */
    heap_poison_range(heap, block->pos + 32, block->size);
    if (block->owner != NULL)
        ((HandleSlot *)block->owner)->payload = NULL;   /* the handle slot that held the payload */
    next = block->next;
    if (next != NULL && !next->used) {
        block->next = next->next;
        if (block->next != NULL)
            block->next->prev = block;
        else
            heap->last = block;
        block->size += next->size + 32;
        heap_poison_range(heap, next->pos, 32);   /* the header merged away: its bytes are payload bytes now */
        nat_heap_block_drop(next);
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
        heap_poison_range(heap, block->pos, 32);
        nat_heap_block_drop(block);
    }
    nat_heap_sync(heap);
}
