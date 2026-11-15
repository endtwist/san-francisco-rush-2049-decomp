/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : lookup_with_output
 *   ROM addr : 0x80096B5C   size: 96 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/lookup_with_output.c (byte-matched; lock src/blob/lookup_with_output.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/lookup_with_output.c (see docs/058). */
#include "pp_rt.h"

s32 pp_lookup_with_output(u32 arg0, s32 arg1, u32 arg2);

/* lookup_with_output @ 0x80096B5C: mechanically ported by port.py */
s32 pp_lookup_with_output(u32 arg0, s32 arg1, u32 arg2)
{
    {
        u32 var_v1;
        (var_v1 = (u32)((((u32)(0)))));
        if ((arg0 != (((u32)(0)))))
            {
                (var_v1 = (u32)(pp_call_i(0x80096B00u, "ii", "func_80096B00", 2, pp_ai((u32)(arg0)), pp_ai((u32)(arg1)))));
            }
        if ((var_v1 == (((u32)(0)))))
            {
                if ((arg2 != ((u32)((((u32)(0)))))))
                    {
                        pp_st_s32(arg2, 0);
                    }
                return 0;
            }
        if ((arg2 != ((u32)((((u32)(0)))))))
            {
                pp_st_s32(arg2, pp_ld_s32(((u32)((((u32)(((u32)(var_v1))) + (u32)((8)) * 1u))))));
            }
        return pp_ld_s32(((u32)((((u32)(((u32)(var_v1))) + (u32)((4)) * 1u)))));
    }
}

PPRet pp_thunk_lookup_with_output(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_lookup_with_output((u32)a[0].v.i, (s32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_lookup_with_output = { "lookup_with_output", 0x80096B5Cu, "iii", 'i', 32, pp_thunk_lookup_with_output, 'g' };
