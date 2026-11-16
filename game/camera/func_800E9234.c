/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E9234
 *   ROM addr : 0x800E9234   size: 148 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800E9234.c (byte-matched; lock src/blob/func_800E9234.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E9234.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E9234(u32 arg0);

/* func_800E9234 @ 0x800E9234: mechanically ported by port.py */
void pp_func_800E9234(u32 arg0)
{
    {
        s8 temp_v0;
        pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((862)) * 1u)))), ((s8)(2)));
        (temp_v0 = (s8)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((860)) * 1u)))))));
        pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((861)) * 1u)))), ((s8)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((862)) * 1u))))))));
        if ((pp_ld_s32(0x801174B4u) & 8))
            {
                pp_st_f32(((0x801526E0u) + (u32)(temp_v0) * 4u), 0x1.4000000000000p+2f);
                pp_st_f32(((0x801526F8u) + (u32)(temp_v0) * 4u), 0x1.4000000000000p+4f);
            }
        else
            {
                pp_st_f32(((0x801526E0u) + (u32)(temp_v0) * 4u), 0x1.8000000000000p+1f);
                pp_st_f32(((0x801526F8u) + (u32)(temp_v0) * 4u), 0x1.0000000000000p+4f);
            }
        pp_st_s8(((0x80152574u) + (u32)(temp_v0) * 1u), ((s8)(1)));
    }
}

PPRet pp_thunk_func_800E9234(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E9234((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E9234 = { "func_800E9234", 0x800E9234u, "i", 'v', 32, pp_thunk_func_800E9234, 'g' };
