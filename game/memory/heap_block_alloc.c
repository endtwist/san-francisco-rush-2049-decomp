/*
 * heap_block_alloc — first-fit block allocator (the caller holds the heap lock).
 *
 * Rounds the size up to 32 and walks the heap's blocks from the first, stopping
 * at the first free block that is big enough. If at least 64 bytes would be
 * left over, the block is split and the remainder becomes a new free block
 * (magic NAT_HEAP_MAGIC, owner 0, tag 0). The chosen block is marked used with the
 * given owner (the handle slot, NULL for none) and tag and its payload is returned. There
 * is no out-of-memory path: it assumes the scan found a block. heap_block_new makes a block
 * header at an address; the other heap files make theirs with it.
 *
 * ROM: 0x80097384 (228 bytes)
 */
#include "native/types.h"
#include "native/nat_heap.h"

void *heap_block_alloc(Heap *heap, u32 size, void *owner, s32 tag);
Block *heap_block_take(Heap *heap, u32 size, void *owner, s32 tag);
Block *heap_block_new(u32 n64, Block *next, Block *prev, u32 size, int used, void *owner, s32 tag);

Block *heap_block_new(u32 n64, Block *next, Block *prev, u32 size, int used, void *owner, s32 tag)
{
    Block *n = (Block *)nat_obj_new(NAT_SID_Block, n64);
    n->next = next;
    n->prev = prev;
    n->size = size;
    n->owner = owner;
    n->used = (s8)used;
    n->tag = (s8)tag;
    n->lock = 0;
    n->magic = NAT_HEAP_MAGIC;
    return n;
}

/* the first-fit step: the block now in use (heap_block_alloc answers its payload) */
Block *heap_block_take(Heap *heap, u32 size, void *owner, s32 tag)
{
    Block *b;
    size = (size + 31) & ~31u;
    for (b = heap->first; b != NULL; b = b->next)
        if (!b->used && b->size >= size)
            break;
    if (b == NULL)
        pp_fault("heap_block_alloc: no free block large enough", size);
    if (b->size - size >= 64) {
        Block *n = heap_block_new(nat_obj_n64(b) + size + 32, b->next, b, b->size - size - 32, 0, NULL, 0);
        if (n->next != NULL)
            n->next->prev = n;
        else
            heap->last = n;
        b->next = n;
        b->size = size;
    }
    b->used = 1;
    b->owner = owner;
    b->tag = (s8)tag;
    return b;
}

void *heap_block_alloc(Heap *heap, u32 size, void *owner, s32 tag)
{
    return nat_heap_block_payload(heap_block_take(heap, size, owner, tag));
}
