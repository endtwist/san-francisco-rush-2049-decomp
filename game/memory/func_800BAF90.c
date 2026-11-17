/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800BAF90
 *   ROM addr : 0x800BAF90   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: memory_res
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_heap_free_total/group.c (byte-matched; lock src/blob/groups/frontier_heap_free_total/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/memory/func_800BAF90.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_heap_or_default(u32 heap);
u32 pp_func_800BAF90(u32 heap);

static /* heap_or_default @ 0x00000000: mechanically ported by port.py */
u32 pp_heap_or_default(u32 heap)
{
    {
        if (heap != 0)
            {
                return heap;
            }
        return pp_ld_u32(0x801527C8u);
    }
}

/* func_800BAF90 @ 0x800BAF90: mechanically ported by port.py */
u32 pp_func_800BAF90(u32 heap)
{
    {
        u32 sum;
        u32 block;
        block = pp_ld_u32(pp_heap_or_default(heap) + 8 /*Heap.first*/);
        sum = 0;
        while (block != 0)
            {
                if (pp_ld_s8(block + 20 /*Block.used*/) == 0)
                    {
                        sum = sum + pp_ld_u32(block + 12 /*Block.size*/);
                    }
                block = pp_ld_u32(block + 4 /*Block.next*/);
            }
        return sum;
    }
}

PPRet pp_thunk_func_800BAF90(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_func_800BAF90(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800BAF90 = { "func_800BAF90", 0x800BAF90u, "i", 'i', 32, pp_thunk_func_800BAF90, 'g' };
