/*
 * heap_block_size — returns the size of the block that holds an address.
 *
 * Under the heap lock, finds the heap for the address (heap_find) and then the
 * tag-0 block (heap_block_find) and returns the block's size field (+12). The
 * file includes a private copy of heap_find (0x80095F8C).
 *
 * ROM: 0x8009731C (104 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

static u32 pp_heap_find(u32 arg0);
u32 pp_heap_block_size(u32 address);

static /* heap_find @ 0x80095F8C */
u32 pp_heap_find(u32 arg0)
{
    {
        s32 var_v0;
        s32 var_v1;
        var_v0 = pp_ld_s32(0x801527C8u);
        var_v1 = 0;
        if (var_v0 != 0)
            {
                do
                    {
                        if (arg0 >= pp_ld_u32((u32)var_v0 + 8 * 1u) && arg0 < pp_ld_u32((u32)var_v0 + 16 * 1u))
                            {
                                var_v1 = var_v0;
                            }
                        var_v0 = pp_ld_s32((u32)var_v0 + 4 * 1u);
                    }
                while (var_v0 != 0);
            }
        return (u32)var_v1;
    }
}

/* heap_block_size @ 0x8009731C */
u32 pp_heap_block_size(u32 address)
{
    {
        u32 owner;
        u32 block;
        u32 result;
        rom_osRecvMesg(0x80152770u, 0, 1);
        owner = pp_heap_find(address);
        block = heap_block_find(owner, address, 0);
        result = pp_ld_u32(block + 12 * 1u);
        rom_osSendMesg(0x80152770u, 0, 0);
        return result;
    }
}

PPRet pp_thunk_heap_block_size(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_heap_block_size(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_heap_block_size = { "heap_block_size", 0x8009731Cu, "i", 'i', 32, pp_thunk_heap_block_size, 'g' };
