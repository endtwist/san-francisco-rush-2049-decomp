/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D1248
 *   ROM addr : 0x800D1248   size: 324 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800D1248.c (byte-matched; lock src/blob/func_800D1248.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D1248.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800D1248(u32 arg0);

/* func_800D1248 @ 0x800D1248: mechanically ported by port.py */
void pp_func_800D1248(u32 arg0)
{
    {
        s16 i;
        s16 idx;
        if ((((s32)(pp_ld_s16(((u32)((((u32)(((u32)(arg0))) + (u32)(1732) * 1u))))))) != (-2)))
            {
                return;
            }
        if (pp_ld_s16(0x8014A96Cu))
            {
                if (pp_ld_s16(0x8014A96Cu))
                    {
                        if (pp_ld_s16(0x8014A96Cu))
                            {
                            }
                    }
            }
        pp_st_s16(((u32)((((u32)(((u32)(arg0))) + (u32)(1820) * 1u)))), ((s16)(0)));
        pp_st_s16(((u32)((((u32)(((u32)(arg0))) + (u32)(1732) * 1u)))), ((s16)((-1))));
        pp_st_f32(((u32)((((u32)(((u32)(arg0))) + (u32)(1748) * 1u)))), pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)(1632) * 1u))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg0))) + (u32)(1752) * 1u)))), pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)(1636) * 1u))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg0))) + (u32)(1756) * 1u)))), pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)(1640) * 1u))))));
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(((u32)(((u32)(((u32)(arg0))) + (u32)(1656) * 1u))))), pp_ai((u32)(((u32)(((u32)(((u32)(arg0))) + (u32)(1760) * 1u))))));
        pp_call_v(0x800D11BCu, "i", "func_800D11BC", 1, pp_ai((u32)(arg0)));
        if ((((f32)(pp_ld_s32(((u32)((((u32)(((u32)(arg0))) + (u32)(1724) * 1u))))))) >= 0x1.6000000000000p+5f))
            {
                pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)(1840) * 1u)))), ((s8)(2)));
                pp_st_s16(((u32)((((u32)(((u32)(arg0))) + (u32)(1014) * 1u)))), ((s16)(2)));
                pp_st_s16(((u32)((((u32)(((u32)(arg0))) + (u32)(1012) * 1u)))), ((s16)(2)));
            }
        else
            {
                pp_st_s8(((u32)((((u32)(((u32)(arg0))) + (u32)(1840) * 1u)))), ((s8)(1)));
                pp_st_s16(((u32)((((u32)(((u32)(arg0))) + (u32)(1014) * 1u)))), ((s16)(1)));
                pp_st_s16(((u32)((((u32)(((u32)(arg0))) + (u32)(1012) * 1u)))), ((s16)(1)));
            }
        pp_st_f32(((u32)((((u32)(((u32)(arg0))) + (u32)(72) * 1u)))), ((f32)(pp_ld_s32(((u32)((((u32)(((u32)(arg0))) + (u32)(1724) * 1u))))))));
        (i = (s16)(((s16)(0))));
        do
            {
                pp_st_f32(((u32)((((u32)(((u32)(((u32)(arg0))) + (u32)((((s32)(i)) * 12)) * 1u)) + (u32)(156) * 1u)))), ((f32)(pp_ld_s32(((u32)((((u32)(((u32)(arg0))) + (u32)(1724) * 1u))))))));
                pp_st_f32(((u32)((((u32)(((u32)(((u32)(arg0))) + (u32)((((s32)(i)) * 92)) * 1u)) + (u32)(1144) * 1u)))), (pp_ld_f32(((u32)((((u32)(((u32)(((u32)(arg0))) + (u32)((((s32)(i)) * 12)) * 1u)) + (u32)(156) * 1u))))) / pp_ld_f32(((u32)((((u32)(((u32)(((u32)(arg0))) + (u32)((((s32)(i)) * 92)) * 1u)) + (u32)(1072) * 1u)))))));
                (i++);
            }
        while ((((s32)(i)) < 4));
        (idx = (s16)(pp_ld_s16(((u32)((((u32)(((u32)(arg0))) + (u32)(1990) * 1u)))))));
        pp_st_s16(((u32)((((u32)(((u32)(0x8014A96Cu))) + (u32)((((s32)(idx)) * 2056)) * 1u)))), ((s16)(1)));
    }
}

PPRet pp_thunk_func_800D1248(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D1248((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D1248 = { "func_800D1248", 0x800D1248u, "i", 'v', 32, pp_thunk_func_800D1248, 'g' };
