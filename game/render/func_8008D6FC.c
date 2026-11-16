/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008D6FC
 *   ROM addr : 0x8008D6FC   size: 104 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008D6FC.c (byte-matched; lock src/blob/func_8008D6FC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008D6FC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8008D6FC(s16 arg0, u32 arg1, u32 arg2);

/* func_8008D6FC @ 0x8008D6FC: mechanically ported by port.py */
void pp_func_8008D6FC(s16 arg0, u32 arg1, u32 arg2)
{
    {
        u32 new_var2;
        u32 temp_a3;
        u32 new_var;
        (new_var = (u32)(((u32)(0x8012E708u))));
        (new_var2 = (u32)(((u32)((((u32)(new_var) + (u32)(((((s32)(arg0)) * 68))) * 1u))))));
        (temp_a3 = (u32)(((u32)(pp_ld_s32(new_var2)))));
        (new_var = (u32)(((u32)((((u32)(temp_a3)))) + (u32)(40) * 1u)));
        if ((arg1 != (((u32)(0)))))
            {
                pp_st_f32((((u32)((((u32)((((u32)(temp_a3)))) + (u32)(36) * 1u))))), ((f32)(pp_ld_f32((((u32)((((u32)((((u32)(arg1)))) + (u32)(0) * 1u)))))))));
                pp_st_f32((((u32)(new_var))), ((f32)(pp_ld_f32((((u32)((((u32)((((u32)(arg1)))) + (u32)(4) * 1u)))))))));
                pp_st_f32((((u32)((((u32)((((u32)(temp_a3)))) + (u32)(44) * 1u))))), ((f32)(pp_ld_f32((((u32)((((u32)((((u32)(arg1)))) + (u32)(8) * 1u)))))))));
            }
        if ((arg2 != (((u32)(0)))))
            {
                pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(arg2)), pp_ai((u32)(temp_a3)));
            }
    }
}

PPRet pp_thunk_func_8008D6FC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8008D6FC((s16)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008D6FC = { "func_8008D6FC", 0x8008D6FCu, "iii", 'v', 32, pp_thunk_func_8008D6FC, 'g' };
