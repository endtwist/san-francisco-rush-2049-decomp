/*
 * heap_block_alloc — first-fit block allocator (the caller holds the heap lock).
 *
 * Rounds the size up to 32 and walks the heap's blocks from the first, stopping
 * at the first free block that is big enough. If at least 64 bytes would be
 * left over, the block is split and the remainder becomes a new free block
 * (magic 0xFEDCBA98, owner 0, tag 0). The chosen block is marked used with the
 * given owner and tag and its payload address (block + 32) is returned. There
 * is no out-of-memory path: it assumes the scan found a block.
 *
 * ROM: 0x80097384 (228 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_heap.h"
#include "rom_calls.h"
#include "native/nat.h"
#undef heap_free     /* rom_calls.h names the registry calls; these files define the functions */
#undef heap_block_find
#undef heap_block_alloc
#undef heap_alloc_at
#undef heap_init

u32 heap_block_alloc(Heap *heap, u32 size, void *owner, s32 tag);
Block *heap_block_new(u32 n64, Block *next, Block *prev, u32 size, int used, void *owner, s32 tag);

/* a block header at the N64 address `n64` (the payload address minus 32 is the game's address of the header); the other heap files make theirs with it */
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

/* heap_block_alloc @ 0x80097384: the first free block of at least `size` bytes (rounded up to 32) is marked used for `owner`
 * (the handle slot, NULL: none) and `tag`; a surplus of 64 bytes or more is split off as a new free block.
 * Returns the payload address (the block's address + 32). */
u32 heap_block_alloc(Heap *heap, u32 size, void *owner, s32 tag)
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
    return nat_obj_n64(b) + 32;
}

PPRet pp_thunk_heap_block_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = heap_block_alloc(nat_heap_at(a[0].v.i), a[1].v.i, a[2].v.i ? nat_map_host(a[2].v.i) : NULL, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_heap_block_alloc = { "heap_block_alloc", 0x80097384u, "iiii", 'i', 32, pp_thunk_heap_block_alloc, 'g' };
