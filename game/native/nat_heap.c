/*
 * nat_heap.c -- the native heap (nat_heap.h): game/memory/heap_*.c on struct Heap and struct Block.
 */
#include "native/nat_heap.h"

#define FREE_HOOKS_MAX 8
static void (*free_hooks[FREE_HOOKS_MAX])(u32 addr, u32 size);
static unsigned nfree_hooks;

void nat_heap_free_hook_add(void (*fn)(u32 addr, u32 size))
{
    unsigned i;

    for (i = 0; i < nfree_hooks; i++) {
        if (free_hooks[i] == fn) {
            return;
        }
    }
    if (nfree_hooks == FREE_HOOKS_MAX) {
        pp_fault("nat_heap_free_hook_add: table full", (u32)nfree_hooks);
    }
    free_hooks[nfree_hooks++] = fn;
}

static u32 n64of(const void *o) { return nat_obj_n64(o); }

Heap *nat_heap_at(u32 heap_n64) { return (Heap *)nat_obj_at(NAT_SID_Heap, heap_n64); }
u32 nat_heap_n64(const Heap *h) { return n64of(h); }

Heap *nat_heap_default(void)
{
    u32 a = nat_peek_u32(NAT_DEFAULT_HEAP_PTR);
    return a ? nat_heap_at(a) : NULL;
}

/* heap_find @ 0x80095F8C: the last heap on the chain whose [first block, end) holds addr */
Heap *nat_heap_find(u32 addr)
{
    Heap *found = NULL;
    for (Heap *h = nat_heap_default(); h; h = h->next)
        if (addr >= n64of(h->first) && addr < h->end) found = h;
    return found;
}

/* heap_block_find @ 0x80095EF4 */
Block *nat_heap_block_find(Heap *h, u32 addr, s32 tag)
{
    u32 p = n64of(h) + 24;                              /* Heap.tbl: {count, slots, next} */
    for (;;) {
        u32 base = nat_peek_u32(p + 4);
        if (p == 0 || base == 0) break;
        if (addr >= base && addr < base + (u32)nat_peek_u32(p) * 4u) { addr = nat_peek_u32(addr); break; }
        p = nat_peek_u32(p + 8);
    }
    Block *b = h->first;
    while (b) {
        if (tag != b->tag || addr < n64of(b) || (b->next && addr >= n64of(b->next))) b = b->next;
        else break;
    }
    return b;
}

static Block *new_block(u32 n64, Block *next, Block *prev, u32 size, int used, void *owner, s32 tag)
{
    Block *n = nat_obj_new(NAT_SID_Block, n64);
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

/* the first-fit step of heap_alloc / heap_init (heap_block_alloc @ 0x80097384) */
static u32 block_alloc(Heap *heap, u32 size, u32 owner, s32 tag)
{
    size = (size + 31) & ~31u;
    Block *b;
    for (b = heap->first; b; b = b->next)
        if (!b->used && b->size >= size) break;
    if (!b) pp_fault("nat_heap: no free block large enough", size);
    if (b->size - size >= 64) {
        Block *n = new_block(n64of(b) + size + 32, b->next, b, b->size - size - 32, 0, NULL, 0);
        if (n->next) n->next->prev = n; else heap->last = n;
        b->next = n;
        b->size = size;
    }
    b->used = 1;
    b->owner = owner ? nat_map_host(owner) : NULL;
    b->tag = (s8)tag;
    return n64of(b) + 32;
}

u32 nat_heap_alloc(Heap *h, u32 size) { return block_alloc(h ? h : nat_heap_default(), size, 0, 0); }

/* heap_alloc_top @ 0x800CC3C0: the first free block that fits, searched from the end, carved from its high end */
u32 nat_heap_alloc_top(Heap *heap, u32 size)
{
    if (!heap) heap = nat_heap_default();
    size = (size + 31) & ~31u;
    Block *b;
    for (b = heap->last; b; b = b->prev)
        if (!b->used && b->size >= size) break;
    if (!b) pp_fault("nat_heap: no free block large enough (top)", size);
    u32 bs = b->size;
    if (bs - size >= 64) {
        Block *n = new_block(n64of(b) + bs - size, b->next, b, size, 1, NULL, 0);
        if (n->next) n->next->prev = n; else heap->last = n;
        b->next = n;
        b->size = bs - size - 32;
        b = n;
    } else {
        b->owner = NULL;
        b->used = 1;
        b->tag = 0;
    }
    return n64of(b) + 32;
}

/* heap_alloc_at @ 0x800A0FDC: a used block whose payload starts at addr */
u32 nat_heap_alloc_at(u32 addr, u32 size)
{
    Heap *heap = nat_heap_find(addr);
    size = (size + 31) & ~31u;
    Block *b;
    for (b = heap->first; b; b = b->next)
        if (addr >= n64of(b) && (!b->next || addr < n64of(b->next))) break;
    u32 result = n64of(b) + 32;
    if (addr != result) {
        u32 bn = addr - 32;
        u32 before = addr - n64of(b) - 32;
        u32 bsize = b->size;
        Block *bnext = b->next, *bprev = b->prev;
        if (before < 64) nat_obj_free(b);                /* the new header overwrites part of the old one: the gap joins the block in front */
        Block *n = new_block(bn, bnext, NULL, bsize - before, 1, NULL, 0);
        if (n->next) n->next->prev = n; else heap->last = n;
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
        result = n64of(b) + 32;
    }
    if (b->size - size >= 64) {
        Block *n = new_block(n64of(b) + size + 32, b->next, b, b->size - size - 32, 0, NULL, 0);
        if (n->next) n->next->prev = n; else heap->last = n;
        b->next = n;
        b->size = size;
    }
    b->owner = NULL;
    b->used = 1;
    b->tag = 0;
    return result;
}

/* heap_free @ 0x80095FD8: free and merge with free neighbours (the poison fill of the payload is not state) */
void nat_heap_free(u32 addr, s32 tag)
{
    Heap *heap = nat_heap_find(addr);
    Block *block = nat_heap_block_find(heap, addr, tag);
    if (!block) pp_fault("nat_heap_free: no such block", addr);
    for (unsigned i = 0; i < nfree_hooks; i++) {
        free_hooks[i](n64of(block) + 32, block->size);
    }
    if (block->owner) nat_poke_u32(nat_map_n64(block->owner), 0);
    Block *next = block->next;
    if (next && !next->used) {
        block->next = next->next;
        if (block->next) block->next->prev = block; else heap->last = block;
        block->size += next->size + 32;
        nat_obj_free(next);
    }
    Block *prev = block->prev;
    block->owner = NULL;
    block->used = 0;
    block->tag = 0;
    block->lock = 0;
    if (prev && !prev->used) {
        prev->next = block->next;
        if (prev->next) prev->next->prev = prev; else heap->last = prev;
        prev->size += block->size + 32;
        nat_obj_free(block);
    }
}

/* heap_block_size @ 0x8009731C */
u32 nat_heap_block_size(u32 addr)
{
    Heap *h = nat_heap_find(addr);
    return nat_heap_block_find(h, addr, 0)->size;
}

/* heap_init @ 0x800E7B44 */
Heap *nat_heap_init(u32 heap_n64, u32 end_n64, u16 count, u16 a)
{
    Heap *h = nat_obj_new(NAT_SID_Heap, heap_n64);
    h->magic = NAT_HEAP_MAGIC;
    h->next = NULL;
    h->end = end_n64;
    u32 first = (heap_n64 + 67) & ~31u;
    Block *b = new_block(first, NULL, NULL, end_n64 - first - 32, 0, NULL, 0);
    h->first = h->last = b;
    h->tbl_count = count;                                /* heap_init(heap, count, a): the first table's slot count, the handle limit */
    h->max_handles = a;
    h->tbl_next = NULL;
    if (count > 0) {
        u32 slots = block_alloc(h, (u32)count * 4, 0, 1);
        h->tbl_slots = nat_map_host(slots);
        for (u32 i = 0; i < (u32)count; i++) nat_poke_u32(slots + 4 * i, 0);
    } else {
        h->tbl_slots = NULL;
    }
    return h;
}
