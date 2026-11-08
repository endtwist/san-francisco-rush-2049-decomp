/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800947F0
 *   ROM addr : 0x800947F0   size: 152 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800947F0.c (byte-matched; lock src/blob/func_800947F0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800947F0.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800947F0(void);

/* func_800947F0 @ 0x800947F0: mechanically ported by port.py */
void pp_func_800947F0(void)
{
    {
        f32 t;
        f32 u;
        ({ u32 _t1 = 0x80118E30u; pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)(pp_ld_f32(((u32)(((s32)(0x8002EB94u)))))))); });
        (t = (f32)(pp_ld_f32(0x80118E30u)));
        pp_st_f32(0x8017A630u, (t + t));
        (u = (f32)(pp_ld_f32(0x8017A630u)));
        pp_st_f32(0x8017A630u, (u - ((f32)(pp_f2i_s32(u)))));
        (u = (f32)(pp_ld_f32(0x8017A630u)));
        if ((u > 0x1.0000000000000p-1f))
            {
                pp_st_f32(0x8017A630u, (0x1.0000000000000p+0f - u));
                (u = (f32)(pp_ld_f32(0x8017A630u)));
            }
        pp_st_f32(0x8017A630u, (u + u));
    }
}

PPRet pp_thunk_func_800947F0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800947F0();
    return r;
}
const PPPortInfo pp_info_func_800947F0 = { "func_800947F0", 0x800947F0u, "", 'v', 32, pp_thunk_func_800947F0, 'g' };
