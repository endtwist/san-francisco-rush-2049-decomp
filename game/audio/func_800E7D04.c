/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E7D04
 *   ROM addr : 0x800E7D04   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/groups/audio_heap/group.c (byte-matched; lock src/blob/groups/audio_heap/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E7D04.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E7D04(void);

/* func_800E7D04 @ 0x800E7D04: mechanically ported by port.py */
void pp_func_800E7D04(void)
{
    {
        u32 h;
        (h = (u32)(((u32)(((((((u32)(0x8017A640u)) + ((u32)(31)))) & ((u32)((~31)))))))));
        pp_st_u32(0x801527C8u, h);
        pp_st_u32((h + 16 /*Heap.end*/), (pp_ld_u32(0x80000318u) | 2147483648u));
        if ((pp_ld_u32((h + 16 /*Heap.end*/)) >= 2151677953u))
            {
                pp_st_s8(0x80156994u, ((s8)(1)));
            }
    }
}

PPRet pp_thunk_func_800E7D04(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E7D04();
    return r;
}
const PPPortInfo pp_info_func_800E7D04 = { "func_800E7D04", 0x800E7D04u, "", 'v', 32, pp_thunk_func_800E7D04, 'g' };
