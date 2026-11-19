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
#include "native/nat_heap.h"
#include "rom_calls.h"

u32 pp_heap_block_size(u32 address);

/* heap_block_size @ 0x8009731C */
u32 pp_heap_block_size(u32 address)
{
    Heap *heap;
    Block *block;
    u32 result;

    rom_osRecvMesg(0x80152770u, 0, 1);
    heap = nat_heap_find(address);
    block = (Block *)nat_obj_at(NAT_SID_Block, heap_block_find(nat_heap_n64(heap), address, 0));
    result = block->size;
    rom_osSendMesg(0x80152770u, 0, 0);
    return result;
}

PPRet pp_thunk_heap_block_size(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_heap_block_size(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_heap_block_size = { "heap_block_size", 0x8009731Cu, "i", 'i', 32, pp_thunk_heap_block_size, 'g' };
