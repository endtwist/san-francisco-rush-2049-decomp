/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E79F8
 *   ROM addr : 0x800E79F8   size: 160 bytes   image: game (0x80086A50)
 *   subsystem: memory_res
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_heap_max/heap_max.c (byte-matched; lock src/blob/groups/frontier_heap_max/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E79F8.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_heap_or_default(u32 heap);
u32 pp_func_800E79F8(u32 heap);
static u32 pp_func_800E79F0(u32 heap);

static /* heap_or_default @ 0x00000000: mechanically ported by port.py */
u32 pp_heap_or_default(u32 heap)
{
    {
        if ((heap != ((u32)(0))))
            {
                return heap;
            }
        return pp_ld_u32(0x801527C8u);
    }
}

/* func_800E79F8 @ 0x800E79F8: mechanically ported by port.py */
u32 pp_func_800E79F8(u32 heap)
{
    {
        u32 largest;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        (largest = (u32)(pp_func_800E79F0(heap)));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80152770u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
        return largest;
    }
}

PPRet pp_thunk_func_800E79F8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800E79F8((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E79F8 = { "func_800E79F8", 0x800E79F8u, "i", 'i', 32, pp_thunk_func_800E79F8, 'g' };

static /* func_800E79F0 @ 0x800E79F0: mechanically ported by port.py */
u32 pp_func_800E79F0(u32 heap)
{
    {
        u32 largest;
        u32 block;
        (block = (u32)(pp_ld_u32((pp_heap_or_default(heap) + 8 /*Heap.first*/))));
        (largest = (u32)(((u32)(0))));
        while ((block != ((u32)(0))))
            {
                if ((((s32)(pp_ld_s8((block + 20 /*Block.used*/)))) == 0))
                    {
                        if ((largest < pp_ld_u32((block + 12 /*Block.size*/))))
                            {
                                (largest = (u32)(pp_ld_u32((block + 12 /*Block.size*/))));
                            }
                    }
                (block = (u32)(pp_ld_u32((block + 4 /*Block.next*/))));
            }
        return largest;
    }
}
