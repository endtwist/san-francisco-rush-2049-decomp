/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D0894
 *   ROM addr : 0x800D0894   size: 80 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800D0894.c (byte-matched; lock src/blob/func_800D0894.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D0894.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800D0894(u32 arg0);

/* func_800D0894 @ 0x800D0894: mechanically ported by port.py */
void pp_func_800D0894(u32 arg0)
{
    {
        u32 temp_v0;
        (temp_v0 = (u32)(pp_ld_u32((((u32)((((u32)((((u32)(arg0)))) + (u32)(0) * 1u))))))));
        pp_st_f32((((u32)((((u32)((((u32)(arg0)))) + (u32)(964) * 1u))))), ((f32)(((((0x1.0e00000000000p+9f / pp_ld_f32((((u32)((((u32)((((u32)(temp_v0)))) + (u32)(80) * 1u)))))))) * pp_ld_f32(0x80124134u))))));
        pp_st_f32((((u32)((((u32)((((u32)(arg0)))) + (u32)(968) * 1u))))), ((f32)(((((pp_ld_f32((((u32)((((u32)((((u32)(temp_v0)))) + (u32)(84) * 1u)))))) * pp_ld_f32((((u32)((((u32)((((u32)(temp_v0)))) + (u32)(80) * 1u)))))))) / ((pp_ld_f32((((u32)((((u32)((((u32)(arg0)))) + (u32)(1468) * 1u)))))) * ((pp_ld_f32((((u32)((((u32)((((u32)(temp_v0)))) + (u32)(144) * 1u)))))) / pp_ld_f32((((u32)((((u32)((((u32)(arg0)))) + (u32)(1480) * 1u)))))))))))))));
    }
}

PPRet pp_thunk_func_800D0894(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D0894((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D0894 = { "func_800D0894", 0x800D0894u, "i", 'v', 32, pp_thunk_func_800D0894, 'g' };
