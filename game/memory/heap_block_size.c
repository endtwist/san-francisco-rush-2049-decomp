/*
 * heap_block_size — returns the size of the block that holds an address.
 *
 * Under the heap lock, finds the heap for the address (heap_find) and then the
 * tag-0 block (heap_block_find) and returns the block's size field (+12). The
 * file included a private copy of heap_find (0x80095F8C).
 *
 * ROM: 0x8009731C (104 bytes)
 *
 * Native: the heap and the block are the native Heap / Block objects (nat_heap_find is heap_find); the block lookup stays the
 * ROM-address call heap_block_find, which takes and returns N64 addresses. The address argument is an N64 address value because
 * the heap hands out N64 addresses.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "rom_calls.h"
#undef heap_block_find
#undef heap_find

u32 pp_heap_block_size(u32 address);
Heap *pp_heap_find(u32 address);   /* heap_find.c */
Block *heap_block_find(Heap *heap, u32 addr, s32 tag);   /* heap_block_find.c */

/* heap_block_size @ 0x8009731C */
u32 pp_heap_block_size(u32 address)
{
    Heap *heap;
    Block *block;
    u32 result;

    nat_heap_lock_take();
    heap = pp_heap_find(address);
    block = heap_block_find(heap, address, 0);
    result = block->size;
    nat_heap_lock_give();
    return result;
}

PPRet pp_thunk_heap_block_size(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_heap_block_size(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_heap_block_size = { "heap_block_size", 0x8009731Cu, "i", 'i', 32, pp_thunk_heap_block_size, 'g' };
