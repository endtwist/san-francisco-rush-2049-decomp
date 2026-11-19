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
#include "native/nat_heap.h"
#include "rom_calls.h"
#undef heap_free     /* rom_calls.h names the registry calls; these files define the functions */
#undef heap_block_find
#undef heap_block_alloc
#undef heap_alloc_at
#undef heap_init

u32 heap_alloc_at(u32 addr, u32 size);

/* a block header at the N64 address `n64` (the payload address minus 32 is the game's address of the header) */
static Block *block_new(u32 n64, Block *next, Block *prev, u32 size, int used, void *owner, s32 tag)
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

/* heap_alloc_at @ 0x800A0FDC: a used block whose payload starts at addr. Takes the heap lock (0x80152770) around the work. */
u32 heap_alloc_at(u32 addr, u32 size)
{
    Heap *heap;
    Block *b;
    u32 result;
    rom_osRecvMesg(0x80152770u, 0, 1);
    heap = nat_heap_at(heap_find(addr));
    size = (size + 31) & ~31u;
    for (b = heap->first; b != NULL; b = b->next)
        if (addr >= nat_obj_n64(b) && (b->next == NULL || addr < nat_obj_n64(b->next)))
            break;
    result = nat_obj_n64(b) + 32;
    if (addr != result) {
        /* the new block starts at addr - 32, inside b */
        u32 header = addr - 32;
        u32 before = addr - nat_obj_n64(b) - 32;
        u32 bsize = b->size;
        Block *bnext = b->next;
        Block *bprev = b->prev;
        Block *n;
        if (before < 64)
            nat_obj_free(b);          /* the gap in front of the new header is under 64 bytes: it joins the block before b */
        n = block_new(header, bnext, NULL, bsize - before, 1, NULL, 0);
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
        result = nat_obj_n64(b) + 32;
    }
    if (b->size - size >= 64) {
        Block *n = block_new(nat_obj_n64(b) + size + 32, b->next, b, b->size - size - 32, 0, NULL, 0);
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
    rom_osSendMesg(0x80152770u, 0, 0);
    return result;
}

PPRet pp_thunk_heap_alloc_at(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = heap_alloc_at(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_heap_alloc_at = { "heap_alloc_at", 0x800A0FDCu, "ii", 'i', 32, pp_thunk_heap_alloc_at, 'g' };
