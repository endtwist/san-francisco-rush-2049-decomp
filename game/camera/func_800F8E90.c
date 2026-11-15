/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800F8E90
 *   ROM addr : 0x800F8E90   size: 56 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F8E90.c (byte-matched; lock src/blob/func_800F8E90.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800F8E90.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800F8E90(s16 arg0);

/* func_800F8E90 @ 0x800F8E90: mechanically ported by port.py */
void pp_func_800F8E90(s16 arg0)
{
    {
        u32 temp_v0;
        u32 new_var;
        u32 new_var2;
        (new_var2 = (u32)(((u32)(0x801526A8u))));
        (temp_v0 = (u32)(((u32)(((u32)(((((s32)(arg0)) * 12))) * 1u + (u32)(new_var2))))));
        (new_var2 = (u32)(((u32)(8) * 1u + (u32)((((u32)(((new_var = (u32)(temp_v0))))))))));
        pp_st_f32((((u32)((((u32)((((u32)(temp_v0)))) + (u32)(0) * 1u))))), 0x0.0p+0f);
        pp_st_f32((((u32)((((u32)((((u32)(temp_v0)))) + (u32)(4) * 1u))))), 0x0.0p+0f);
        pp_st_f32((((u32)(new_var2))), 0x0.0p+0f);
    }
}

PPRet pp_thunk_func_800F8E90(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800F8E90((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800F8E90 = { "func_800F8E90", 0x800F8E90u, "i", 'v', 32, pp_thunk_func_800F8E90, 'g' };
