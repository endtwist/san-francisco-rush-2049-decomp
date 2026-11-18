/*
 * heap_block_use_count_adjust — raises or lowers the use count of a heap block.
 *
 * Under the heap lock (queue 0x80152770) it finds the heap containing the
 * address (heap_find, over the heap list at *0x801527C8) and its tag-0 block
 * (heap_block_find). If the block's word at +16 is non-zero nothing changes.
 * Otherwise byte +22 of the block is decremented when the second argument is
 * non-zero (stopping at 0) and incremented otherwise (stopping at 255). Nothing
 * here concerns audio loops.
 *
 * heap_find and heap_block_find are the native heap's (nat_heap.h): a heap is a
 * Heap object and its blocks are Block objects chained by pointers.
 *
 * ROM: 0x800962D4 (184 bytes)
 * ROM: 0x80095F8C (76 bytes)  heap_find
 * ROM: 0x80095EF4 (152 bytes)  heap_block_find
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_heap.h"
#include "rom_calls.h"

void pp_heap_block_use_count_adjust(u32 address, s32 decrement);

void pp_heap_block_use_count_adjust(u32 address, s32 decrement)
{
    rom_osRecvMesg(0x80152770u, 0, 1);
    Heap *owner = nat_heap_find(address);
    Block *block = nat_heap_block_find(owner, address, 0);
    if (block->owner != NULL) {
        rom_osSendMesg(0x80152770u, 0, 0);
        return;
    }
    if (decrement) {
        if (block->lock > 0)
            block->lock--;
    } else {
        if (block->lock < 255)
            block->lock++;
    }
    rom_osSendMesg(0x80152770u, 0, 0);
}

PPRet pp_thunk_heap_block_use_count_adjust(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_heap_block_use_count_adjust(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_heap_block_use_count_adjust = { "heap_block_use_count_adjust", 0x800962D4u, "ii", 'v', 32, pp_thunk_heap_block_use_count_adjust, 'g' };
