/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008C544
 *   ROM addr : 0x8008C544   size: 156 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008C544.c (byte-matched; lock src/blob/func_8008C544.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008C544.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8008C544(u32 v, u32 out, u32 m);

/* func_8008C544 @ 0x8008C544: mechanically ported by port.py */
void pp_func_8008C544(u32 v, u32 out, u32 m)
{
    {
        pp_st_f32((out + (u32)(0) * 4u), (((pp_ld_f32((v + (u32)(0) * 4u)) * pp_ld_f32((m + (u32)(0) * 4u))) - (pp_ld_f32((v + (u32)(1) * 4u)) * pp_ld_f32((m + (u32)(3) * 4u)))) - (pp_ld_f32((v + (u32)(2) * 4u)) * pp_ld_f32((m + (u32)(6) * 4u)))));
        pp_st_f32((out + (u32)(1) * 4u), (((((-pp_ld_f32((v + (u32)(0) * 4u))) * pp_ld_f32((m + (u32)(1) * 4u))) + (pp_ld_f32((v + (u32)(1) * 4u)) * pp_ld_f32((m + (u32)(4) * 4u))))) + (pp_ld_f32((v + (u32)(2) * 4u)) * pp_ld_f32((m + (u32)(7) * 4u)))));
        pp_st_f32((out + (u32)(2) * 4u), (((((-pp_ld_f32((v + (u32)(0) * 4u))) * pp_ld_f32((m + (u32)(2) * 4u))) + (pp_ld_f32((v + (u32)(1) * 4u)) * pp_ld_f32((m + (u32)(5) * 4u))))) + (pp_ld_f32((v + (u32)(2) * 4u)) * pp_ld_f32((m + (u32)(8) * 4u)))));
    }
}

PPRet pp_thunk_func_8008C544(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8008C544((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008C544 = { "func_8008C544", 0x8008C544u, "iii", 'v', 32, pp_thunk_func_8008C544, 'g' };
