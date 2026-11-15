/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : vector_copy_scale
 *   ROM addr : 0x8008B474   size: 80 bytes   image: game (0x80086A50)
 *   subsystem: math
 *   source   : SFRush2049-decomp/src/blob/vector_copy_scale.c (byte-matched; lock src/blob/vector_copy_scale.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/vector_copy_scale.c (see docs/058). */
#include "pp_rt.h"

void pp_vector_copy_scale(u32 arg0, u32 arg1);

/* vector_copy_scale @ 0x8008B474: mechanically ported by port.py */
void pp_vector_copy_scale(u32 arg0, u32 arg1)
{
    {
        f32 temp_f0;
        (temp_f0 = (f32)(pp_call_f(0x8008B424u, "i", "func_8008B424", 1, pp_ai((u32)(arg0)))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((0)) * 1u)))), ((f32)(((pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((0)) * 1u))))) * temp_f0)))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((4)) * 1u)))), ((f32)(((pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u))))) * temp_f0)))));
        pp_st_f32(((u32)((((u32)(((u32)(arg1))) + (u32)((8)) * 1u)))), ((f32)(((pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((8)) * 1u))))) * temp_f0)))));
    }
}

PPRet pp_thunk_vector_copy_scale(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_vector_copy_scale((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_vector_copy_scale = { "vector_copy_scale", 0x8008B474u, "ii", 'v', 32, pp_thunk_vector_copy_scale, 'g' };
