/*
 * heap_block_find — finds the heap block that holds an address.
 *
 * If addr lies inside one of the heap's handle-table slot arrays (the chain
 * starting at heap+24), it is replaced by the payload address stored in that
 * slot. It then walks the heap's blocks and returns the first one whose tag
 * byte equals tag and that contains the address (block <= addr < next block).
 * Returns 0 when the walk ends without a match.
 *
 * ROM: 0x80095EF4 (152 bytes)
 */
#include "pp_rt.h"

u32 pp_heap_block_find(u32 heap, u32 addr, s32 tag);

/* heap_block_find @ 0x80095EF4 */
u32 pp_heap_block_find(u32 heap, u32 addr, s32 tag)
{
    {
        u32 p;
        u32 b;
        p = heap + 24 /*Heap.pool*/;
        while (1)
            {
                if (p == 0 || pp_ld_u32(p + 4 /*Pool.base*/) == 0)
                    break;
                if (addr >= pp_ld_u32(p + 4 /*Pool.base*/) && addr < pp_ld_u32(p + 4 /*Pool.base*/) + (u32)pp_ld_s32(p + 0 /*Pool.count*/) * 4u)
                    {
                        addr = pp_ld_u32(addr);
                        break;
                    }
                p = pp_ld_u32(p + 8 /*Pool.next*/);
            }
        b = pp_ld_u32(heap + 8 /*Heap.blocks*/);
        while (b != 0)
            {
                if (tag != pp_ld_s8(b + 21 /*Block.tag*/) || addr < b || (pp_ld_u32(b + 4 /*Block.next*/) != 0 && addr >= pp_ld_u32(b + 4 /*Block.next*/)))
                    {
                        b = pp_ld_u32(b + 4 /*Block.next*/);
                    }
                else
                    break;
            }
        return b;
    }
}

PPRet pp_thunk_heap_block_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_heap_block_find(a[0].v.i, a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_heap_block_find = { "heap_block_find", 0x80095EF4u, "iii", 'i', 32, pp_thunk_heap_block_find, 'g' };
