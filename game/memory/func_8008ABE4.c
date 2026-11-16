/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008ABE4
 *   ROM addr : 0x8008ABE4   size: 144 bytes   image: game (0x80086A50)
 *   subsystem: memory_res
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_dma_queue_next/func_8008ABE4.c (byte-matched; lock src/blob/groups/frontier_dma_queue_next/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008ABE4.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_8008ABE4(void);

/* func_8008ABE4 @ 0x8008ABE4: mechanically ported by port.py */
s32 pp_func_8008ABE4(void)
{
    {
        if ((((s32)(pp_ld_u16((0x80153F10u + 4 /*.next*/)))) < ((s32)(pp_ld_u16((0x80153F10u + 2 /*.count*/))))))
            {
                ({ u32 _t1 = (0x80153F10u + 4 /*.next*/); u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o + 1); pp_st_u16(_t1, _n); _o; });
                ((s32)pp_call_i(0x80008630u, "iiiiiii", "__osPiRawStartDma", 7, pp_ai((u32)(0x80161438u)), pp_ai((u32)(1)), pp_ai((u32)(0)), pp_ai((u32)(pp_ld_u32(((pp_ld_u32((0x80153F10u + 8 /*.reqs*/)) + (u32)((((s32)(pp_ld_u16((0x80153F10u + 4 /*.next*/)))) - 1)) * 12u) + 4 /*.devAddr*/)))), pp_ai((u32)(pp_ld_u32(((pp_ld_u32((0x80153F10u + 8 /*.reqs*/)) + (u32)((((s32)(pp_ld_u16((0x80153F10u + 4 /*.next*/)))) - 1)) * 12u) + 8 /*.vAddr*/)))), pp_ai((u32)(pp_ld_u32(((pp_ld_u32((0x80153F10u + 8 /*.reqs*/)) + (u32)((((s32)(pp_ld_u16((0x80153F10u + 4 /*.next*/)))) - 1)) * 12u) + 0 /*.size*/)))), pp_ai((u32)(0x80153E68u))));
                return 1;
            }
        return 0;
    }
}

PPRet pp_thunk_func_8008ABE4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_8008ABE4();
    return r;
}
const PPPortInfo pp_info_func_8008ABE4 = { "func_8008ABE4", 0x8008ABE4u, "", 'i', 32, pp_thunk_func_8008ABE4, 'g' };
