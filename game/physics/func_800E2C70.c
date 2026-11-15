/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E2C70
 *   ROM addr : 0x800E2C70   size: 80 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800E2C70.c (byte-matched; lock src/blob/func_800E2C70.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E2C70.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E2C70(u32 arg0);

/* func_800E2C70 @ 0x800E2C70: mechanically ported by port.py */
void pp_func_800E2C70(u32 arg0)
{
    {
        pp_st_f32((((u32)((((u32)(arg0) + (u32)(1064) * 1u))))), (pp_ld_f32((((u32)((((u32)(pp_ld_u32((((u32)((((u32)(arg0) + (u32)(4) * 1u))))))) + (u32)(12) * 1u)))))) * pp_ld_f32((((u32)((((u32)((((u32)((0x80110EC0u))))) + (u32)(((((((s32)(pp_ld_s16((((u32)((((u32)(arg0) + (u32)(1012) * 1u)))))))) * 4)) + ((((s32)(pp_ld_s8((((u32)((((u32)(arg0) + (u32)(9) * 1u)))))))) * 24))))) * 1u))))))));
        pp_st_f32((((u32)((((u32)(arg0) + (u32)(1068) * 1u))))), (pp_ld_f32((((u32)((((u32)(pp_ld_u32((((u32)((((u32)(arg0) + (u32)(0) * 1u))))))) + (u32)(164) * 1u)))))) * pp_ld_f32((((u32)((((u32)(arg0) + (u32)(1064) * 1u))))))));
    }
}

PPRet pp_thunk_func_800E2C70(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E2C70((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E2C70 = { "func_800E2C70", 0x800E2C70u, "i", 'v', 32, pp_thunk_func_800E2C70, 'g' };
