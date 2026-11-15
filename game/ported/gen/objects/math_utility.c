/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : math_utility
 *   ROM addr : 0x8008D6B0   size: 76 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/math_utility.c (byte-matched; lock src/blob/math_utility.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/math_utility.c (see docs/058). */
#include "pp_rt.h"

void pp_math_utility(u32 arg0, u32 arg1);

/* math_utility @ 0x8008D6B0: mechanically ported by port.py */
void pp_math_utility(u32 arg0, u32 arg1)
{
    {
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((0)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((0)) * 1u))))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((4)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u))))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((8)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((8)) * 1u))))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((12)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((12)) * 1u))))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((16)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((16)) * 1u))))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((20)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((20)) * 1u))))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((24)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((24)) * 1u))))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((28)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((28)) * 1u))))))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((32)) * 1u)))), ((f32)(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((32)) * 1u))))))));
    }
}

PPRet pp_thunk_math_utility(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_math_utility((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_math_utility = { "math_utility", 0x8008D6B0u, "ii", 'v', 32, pp_thunk_math_utility, 'g' };
