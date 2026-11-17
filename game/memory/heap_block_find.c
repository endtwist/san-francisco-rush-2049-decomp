/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : heap_block_find
 *   ROM addr : 0x80095EF4   size: 152 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_80095EF4.c (byte-matched; lock src/blob/func_80095EF4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/memory/heap_block_find.c (see docs/058). */
#include "pp_rt.h"

u32 pp_heap_block_find(u32 heap, u32 addr, s32 tag);

/* heap_block_find @ 0x80095EF4: mechanically ported by port.py */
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
