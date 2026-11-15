/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A61B0
 *   ROM addr : 0x800A61B0   size: 148 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/func_800A61B0.c (byte-matched; lock src/blob/func_800A61B0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A61B0.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A61B0(u32 arg0, u32 arg1, u32 arg2);

/* func_800A61B0 @ 0x800A61B0: mechanically ported by port.py */
void pp_func_800A61B0(u32 arg0, u32 arg1, u32 arg2)
{
    {
        pp_st_f32((arg1 + (u32)(0) * 4u), ((((pp_ld_f32((arg0 + (u32)(0) * 4u)) * pp_ld_f32((arg2 + (u32)(0) * 4u))) + (pp_ld_f32((arg0 + (u32)(1) * 4u)) * pp_ld_f32((arg2 + (u32)(1) * 4u))))) + (pp_ld_f32((arg0 + (u32)(2) * 4u)) * pp_ld_f32((arg2 + (u32)(2) * 4u)))));
        pp_st_f32((arg1 + (u32)(1) * 4u), ((((pp_ld_f32((arg0 + (u32)(0) * 4u)) * pp_ld_f32((arg2 + (u32)(3) * 4u))) + (pp_ld_f32((arg0 + (u32)(1) * 4u)) * pp_ld_f32((arg2 + (u32)(4) * 4u))))) + (pp_ld_f32((arg0 + (u32)(2) * 4u)) * pp_ld_f32((arg2 + (u32)(5) * 4u)))));
        pp_st_f32((arg1 + (u32)(2) * 4u), ((((pp_ld_f32((arg0 + (u32)(0) * 4u)) * pp_ld_f32((arg2 + (u32)(6) * 4u))) + (pp_ld_f32((arg0 + (u32)(1) * 4u)) * pp_ld_f32((arg2 + (u32)(7) * 4u))))) + (pp_ld_f32((arg0 + (u32)(2) * 4u)) * pp_ld_f32((arg2 + (u32)(8) * 4u)))));
    }
}

PPRet pp_thunk_func_800A61B0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A61B0((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A61B0 = { "func_800A61B0", 0x800A61B0u, "iii", 'v', 32, pp_thunk_func_800A61B0, 'g' };
