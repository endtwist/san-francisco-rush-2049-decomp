/*
 * heap_alloc_at — claims a heap block at a fixed address.
 *
 * Under the heap lock it finds the heap that contains `at` and the block that holds it, writes
 * a new used block header 32 bytes in front of `at` (owner 0, tag 0) and returns the payload
 * (`at`). A gap in front of the new block of 64 bytes or more stays behind as a free block; a
 * smaller gap is added to the preceding block. Space after the new block is split off as a free
 * block when at least 64 bytes remain. The size is rounded up to 32. The overlay loader uses it
 * to reserve an overlay's load area.
 *
 * ROM: 0x800A0FDC (520 bytes)
 */
#include "native/types.h"
#include "native/nat_host.h"

void *heap_alloc_at(void *at, u32 size);

Block *heap_block_new(Heap *heap, u32 pos, Block *next, Block *prev, u32 size, int used, void *owner, s32 tag);   /* heap_block_alloc.c */
Heap *pp_heap_find(const void *payload);   /* heap_find.c */

void *heap_alloc_at(void *at, u32 size)
{
    Heap *heap;
    Block *b;
    u32 pos;
    void *result;
    nat_heap_lock_take();
    heap = pp_heap_find(at);
    pos = nat_heap_pos_of(heap, at);
    size = (size + 31) & ~31u;
    for (b = heap->first; b != NULL; b = b->next)
        if (pos >= b->pos && (b->next == NULL || pos < b->next->pos))
            break;
    if (pos != b->pos + 32) {
        /* the new block starts at pos - 32, inside b */
        u32 header = pos - 32;
        u32 before = pos - b->pos - 32;
        u32 bsize = b->size;
        Block *bnext = b->next;
        Block *bprev = b->prev;
        Block *n;
        if (before < 64)
            nat_heap_block_drop(b);   /* the gap in front of the new header is under 64 bytes: it joins the block before b */
        n = heap_block_new(heap, header, bnext, NULL, bsize - before, 1, NULL, 0);
        if (n->next != NULL)
            n->next->prev = n;
        else
            heap->last = n;
        if (before >= 64) {
            n->prev = b;
            b->next = n;
            b->size = bsize - n->size - 32;
        } else {
            n->prev = bprev;
            bprev->next = n;
            bprev->size += before;
        }
        b = n;
    }
    if (b->size - size >= 64) {
        Block *n = heap_block_new(heap, b->pos + size + 32, b->next, b, b->size - size - 32, 0, NULL, 0);
        if (n->next != NULL)
            n->next->prev = n;
        else
            heap->last = n;
        b->next = n;
        b->size = size;
    }
    b->owner = NULL;
    b->used = 1;
    b->tag = 0;
    result = nat_heap_block_payload(b);
    nat_heap_sync(heap);
    nat_heap_lock_give();
    return result;
}
