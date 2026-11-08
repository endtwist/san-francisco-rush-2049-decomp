/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8009E9D8
 *   ROM addr : 0x8009E9D8   size: 144 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_8009E9D8.c (byte-matched; lock src/blob/func_8009E9D8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8009E9D8.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8009E9D8(u32 m);

/* func_8009E9D8 @ 0x8009E9D8: mechanically ported by port.py */
void pp_func_8009E9D8(u32 m)
{
    {
        f32 a;
        f32 b;
        f32 len;
        (a = (f32)(pp_ld_f32((0x801613F0u + (u32)(2) * 4u))));
        (b = (f32)(pp_ld_f32((0x801613F0u + (u32)(10) * 4u))));
        (len = (f32)(sqrtf(((a * a) + (b * b)))));
        if ((len < pp_ld_f32(0x80123B00u)))
            {
                (a = (f32)(0x0.0p+0f));
                (b = (f32)(0x1.0000000000000p+0f));
            }
        else
            {
                (a = (f32)((f32)a / (f32)(len)));
                (b = (f32)((f32)b / (f32)(len)));
            }
        pp_st_f32((m + (u32)(0) * 4u), (-b));
        pp_st_f32((m + (u32)(4) * 4u), 0x0.0p+0f);
        pp_st_f32((m + (u32)(8) * 4u), (-a));
        pp_st_f32((m + (u32)(1) * 4u), 0x0.0p+0f);
        pp_st_f32((m + (u32)(9) * 4u), 0x0.0p+0f);
        pp_st_f32((m + (u32)(2) * 4u), a);
        pp_st_f32((m + (u32)(6) * 4u), 0x0.0p+0f);
        pp_st_f32((m + (u32)(10) * 4u), (-b));
        pp_st_f32((m + (u32)(5) * 4u), 0x1.0000000000000p+0f);
    }
}

PPRet pp_thunk_func_8009E9D8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8009E9D8((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8009E9D8 = { "func_8009E9D8", 0x8009E9D8u, "i", 'v', 32, pp_thunk_func_8009E9D8, 'g' };
