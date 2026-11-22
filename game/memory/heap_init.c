/*
 * heap_init — sets up a heap header and its single free block.
 *
 * Expects heap+16 (the end address) to be filled in already. Writes the header
 * magic 0xFEDCBA98, a null next heap, and puts the first block at
 * (heap + 67) & ~31 (the first 32-byte boundary after the header), spanning to
 * the end as one free block (size = end - first - 32). Sets the last block, the
 * handle limit (+20, the third argument) and the first handle table's count
 * (the second argument). When count is above 0 it allocates the slot array
 * (count * 4 bytes, tag 1) and zeroes it; otherwise the slot pointer is null.
 * The file includes a private copy of heap_block_alloc.
 *
 * ROM: 0x800E7B44 (232 bytes)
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

void heap_init(Heap *heap, u16 count, u16 a);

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

/* the static helper of the original: heap_block_alloc @ 0x80097384: the first free block of at least `size` bytes (rounded up to 32) is marked used for `owner`
 * (the N64 address of the handle slot, 0: none) and `tag`; a surplus of 64 bytes or more is split off as a new free block.
 * Returns the payload address (the block's address + 32). */
static u32 block_alloc(Heap *heap, u32 size, u32 owner, s32 tag)
{
    Block *b;
    size = (size + 31) & ~31u;
    for (b = heap->first; b != NULL; b = b->next)
        if (!b->used && b->size >= size)
            break;
    if (b == NULL)
        pp_fault("heap_block_alloc: no free block large enough", size);
    if (b->size - size >= 64) {
        Block *n = block_new(nat_obj_n64(b) + size + 32, b->next, b, b->size - size - 32, 0, NULL, 0);
        if (n->next != NULL)
            n->next->prev = n;
        else
            heap->last = n;
        b->next = n;
        b->size = size;
    }
    b->used = 1;
    b->owner = owner ? nat_map_host(owner) : NULL;
    b->tag = (s8)tag;
    return nat_obj_n64(b) + 32;
}

/* heap_init @ 0x800E7B44: the header at `heap` (its end address already set by the caller): one free block from the first
 * 32-byte boundary after the header, and the first handle table of `count` slots (allocated from the heap itself). */
void heap_init(Heap *heap, u16 count, u16 a)
{
    u32 base = nat_obj_n64(heap);
    u32 first = (base + 67) & ~31u;
    Block *b;
    heap->magic = NAT_HEAP_MAGIC;
    heap->next = NULL;
    b = block_new(first, NULL, NULL, heap->end - first - 32, 0, NULL, 0);
    heap->first = b;
    heap->last = b;
    heap->tbl_count = count;
    heap->max_handles = a;
    heap->tbl_next = NULL;
    if (count > 0) {
        u32 slots = block_alloc(heap, (u32)count * 4, 0, 1);
        heap->tbl_slots = nat_map_host(slots);
        rom_memset(slots, 0, count * 4);
    } else {
        heap->tbl_slots = NULL;
    }
}

PPRet pp_thunk_heap_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    heap_init((Heap *)nat_obj_at(NAT_SID_Heap, a[0].v.i), (u16)a[1].v.i, (u16)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_heap_init = { "heap_init", 0x800E7B44u, "iii", 'v', 32, pp_thunk_heap_init, 'g' };
