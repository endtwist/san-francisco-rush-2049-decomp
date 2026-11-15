/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D5828
 *   ROM addr : 0x800D5828   size: 100 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800D5828.c (byte-matched; lock src/blob/func_800D5828.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D5828.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800D5828(s16 arg0);

/* func_800D5828 @ 0x800D5828: mechanically ported by port.py */
void pp_func_800D5828(s16 arg0)
{
    {
        u32 sp1C;
        u32 temp_a0;
        (temp_a0 = (u32)(((u32)(((u32)((((u32)(((((s32)(arg0)) * 2056))) * 1u + (u32)((((u32)((0x8014A250u)))))))))))));
        if (1)
            {
                pp_st_s16((((u32)((((u32)((((u32)(temp_a0)))) + (u32)(1820) * 1u))))), ((s16)(0)));
                (sp1C = (u32)(temp_a0));
                pp_call_v(0x800D5524u, "i", "func_800D5524", 1, pp_ai((u32)(temp_a0)));
                pp_st_f32((((u32)((((u32)((((u32)(temp_a0)))) + (u32)(2044) * 1u))))), 0x0.0p+0f);
                pp_st_f32((((u32)((((u32)((((u32)(temp_a0)))) + (u32)(2048) * 1u))))), 0x0.0p+0f);
            }
        pp_st_f32((((u32)((((u32)((((u32)(temp_a0)))) + (u32)(2052) * 1u))))), 0x0.0p+0f);
        pp_st_f32((((u32)((((u32)((((u32)(temp_a0)))) + (u32)(2040) * 1u))))), 0x0.0p+0f);
    }
}

PPRet pp_thunk_func_800D5828(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D5828((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D5828 = { "func_800D5828", 0x800D5828u, "i", 'v', 32, pp_thunk_func_800D5828, 'g' };
