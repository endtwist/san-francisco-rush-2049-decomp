/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B9F60
 *   ROM addr : 0x800B9F60   size: 172 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/func_800B9F60.c (byte-matched; lock src/blob/func_800B9F60.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B9F60.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800B9F60(s32 arg0, s32 arg1, u32 arg2, u32 arg3);

/* func_800B9F60 @ 0x800B9F60: mechanically ported by port.py */
void pp_func_800B9F60(s32 arg0, s32 arg1, u32 arg2, u32 arg3)
{
    {
        u32 r;
        s32 temp_v0;
        u32 new_var;
        u32 g;
        (new_var = (u32)(((u32)(1))));
        (g = (u32)(0x801407F0u));
        if ((arg0 >= 0))
            {
                (temp_v0 = (s32)((arg0 * 16)));
                (r = (u32)(((u32)(pp_ld_u32((g + 12 /*.recs*/))) + (u32)(temp_v0) * 1u)));
                if ((((((u32)(arg1)) + new_var)) == ((u32)(pp_ld_u16(((u32)((((u32)(r) + (u32)(10) * 1u)))))))))
                    {
                        pp_st_s32(arg3, ((s32)(pp_ld_u16(((u32)((((u32)(r) + (u32)(6) * 1u))))))));
                        pp_st_s32(arg2, ((s32)(pp_ld_s8(((u32)((((u32)(((u32)(pp_ld_u32((g + 12 /*.recs*/))) + (u32)(temp_v0) * 1u)) + (u32)(4) * 1u))))))));
                        return;
                    }
                pp_st_s32(arg3, (arg1 + 1));
                pp_st_s32(arg2, arg0);
                return;
            }
        if ((((u32)(pp_ld_u16((g + 0 /*.w0*/)))) == ((((u32)(arg1)) + new_var))))
            {
                pp_st_s32(arg3, ((s32)(pp_ld_s16(((u32)((((u32)(((((u32)(0x80151CE8u))) + (u32)(pp_ld_s16(((u32)((((u32)(((u32)(0x80151CE8u))) + (u32)(2) * 1u)))))) * 80u)) + (u32)(46) * 1u))))))));
            }
        else
            {
                pp_st_s32(arg3, (arg1 + 1));
            }
        if ((arg2 != ((u32)(0))))
            {
                pp_st_s32(arg2, ((s32)((-new_var))));
            }
    }
}

PPRet pp_thunk_func_800B9F60(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B9F60((s32)a[0].v.i, (s32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B9F60 = { "func_800B9F60", 0x800B9F60u, "iiii", 'v', 32, pp_thunk_func_800B9F60, 'g' };
