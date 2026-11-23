/*
 * heap_alloc_at — claims a heap block at a fixed address.
 *
 * Under the heap lock it finds the heap that contains addr and the block that
 * holds addr, writes a new used block header at addr - 32 (owner 0, tag 0) and
 * returns the payload address (addr). A gap in front of the new block of 64
 * bytes or more stays behind as a free block; a smaller gap is added to the
 * preceding block. Space after the new block is split off as a free block when
 * at least 64 bytes remain. The size is rounded up to 32. The overlay loader
 * uses it to reserve an overlay's load area.
 *
 * ROM: 0x800A0FDC (520 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"

void *heap_alloc_at(void *at, u32 size);

Block *heap_block_new(u32 n64, Block *next, Block *prev, u32 size, int used, void *owner, s32 tag);   /* heap_block_alloc.c */
Heap *pp_heap_find(const void *payload);   /* heap_find.c */

/* heap_alloc_at @ 0x800A0FDC: a used block whose payload starts at `at` (the address of the claim: an overlay's load address). Takes the
 * heap lock (0x80152770) around the work. Returns the payload of the block. */
void *heap_alloc_at(void *at, u32 size)
{
    Heap *heap;
    Block *b;
    u32 addr = nat_map_n64(at);
    void *result;
    nat_heap_lock_take();
    heap = pp_heap_find(at);
    size = (size + 31) & ~31u;
    for (b = heap->first; b != NULL; b = b->next)
        if (addr >= nat_obj_n64(b) && (b->next == NULL || addr < nat_obj_n64(b->next)))
            break;
    if (addr != nat_obj_n64(b) + 32) {
        /* the new block starts at addr - 32, inside b */
        u32 header = addr - 32;
        u32 before = addr - nat_obj_n64(b) - 32;
        u32 bsize = b->size;
        Block *bnext = b->next;
        Block *bprev = b->prev;
        Block *n;
        if (before < 64)
            nat_obj_free(b);          /* the gap in front of the new header is under 64 bytes: it joins the block before b */
        n = heap_block_new(header, bnext, NULL, bsize - before, 1, NULL, 0);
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
        Block *n = heap_block_new(nat_obj_n64(b) + size + 32, b->next, b, b->size - size - 32, 0, NULL, 0);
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
    nat_heap_lock_give();
    return result;
}

PPRet pp_thunk_heap_alloc_at(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = nat_map_n64(heap_alloc_at(nat_map_host(a[0].v.i), a[1].v.i));
    return r;
}
const PPPortInfo pp_info_heap_alloc_at = { "heap_alloc_at", 0x800A0FDCu, "ii", 'i', 32, pp_thunk_heap_alloc_at, 'g' };
