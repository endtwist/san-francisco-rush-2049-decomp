/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80105DA8
 *   ROM addr : 0x80105DA8   size: 256 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80105DA8.c (byte-matched; lock src/blob/func_80105DA8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80105DA8.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_80105DA8(u32 arg0);

/* func_80105DA8 @ 0x80105DA8: mechanically ported by port.py */
s32 pp_func_80105DA8(u32 arg0)
{
    {
        s32 temp_v0;
        u32 temp_v1;
        if (((((((s32)(((s8)(pp_ld_u8(0x80142760u))))) == 0)) || (((temp_v1 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(arg0))) + (u32)((44)) * 1u))))))), ((temp_v1 >= ((u32)(((s16)(pp_ld_u16(0x80151AD0u)))))))))) || ((((s32)(pp_ld_s8((((u32)(((u32)(0x80152907u))) + (u32)(((((s32)(pp_ld_s16(((u32)((((u32)(((u32)(0x8014AA16u))) + (u32)((temp_v1 * ((u32)(2056)))) * 1u))))))) * 952))) * 1u))))) == 1))))
            {
                if ((((s32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((26)) * 1u))))))) != 1))
                    {
                        pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((26)) * 1u)))), ((s8)(1)));
                        pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(arg0)));
                    }
                return ((s32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((26)) * 1u)))))));
            }
        (temp_v0 = (s32)(((s32)((temp_v1 * ((u32)(8)))))));
        pp_st_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((14)) * 1u)))), ((s16)(((pp_ld_s32(((u32)((((u32)(((u32)(((((u32)(((u32)(((u32)(0x801160C8u))) + (u32)(((((s32)(((s16)(pp_ld_u16(0x80151AD0u))))) << 5))) * 1u)) + (u32)(temp_v0) * 1u)))))) + (u32)(((-32))) * 1u))))) - (pp_div_s32(((s32)(((s16)(pp_ld_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((20)) * 1u))))))))), 2)))))));
        pp_st_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((16)) * 1u)))), ((s16)(pp_ld_s32(((u32)((((u32)(((u32)(((((u32)(((u32)(((u32)(0x801160C8u))) + (u32)(((((s32)(((s16)(pp_ld_u16(0x80151AD0u))))) << 5))) * 1u)) + (u32)(temp_v0) * 1u)))))) + (u32)(((-28))) * 1u))))))));
        pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(arg0)));
        return 1;
    }
}

PPRet pp_thunk_func_80105DA8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_80105DA8((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80105DA8 = { "func_80105DA8", 0x80105DA8u, "i", 'i', 32, pp_thunk_func_80105DA8, 'g' };
