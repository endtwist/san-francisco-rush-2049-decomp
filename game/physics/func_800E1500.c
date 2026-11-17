/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E1500
 *   ROM addr : 0x800E1500   size: 64 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800E1500.c (byte-matched; lock src/blob/func_800E1500.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/func_800E1500.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E1500(u32 arg0, u32 arg1, u32 arg2);

/* func_800E1500 @ 0x800E1500: mechanically ported by port.py */
void pp_func_800E1500(u32 arg0, u32 arg1, u32 arg2)
{
    {
        pp_st_f32(arg2 + 0 * 4u, pp_ld_f32(arg1 + 0 * 4u) * pp_ld_f32(pp_ld_u32(arg0) + 3 * 4u));
        pp_st_f32(arg2 + 1 * 4u, pp_ld_f32(arg1 + 1 * 4u) * pp_ld_f32(pp_ld_u32(arg0) + 4 * 4u));
        pp_st_f32(arg2 + 2 * 4u, pp_ld_f32(arg1 + 2 * 4u) * pp_ld_f32(pp_ld_u32(arg0) + 5 * 4u));
    }
}

PPRet pp_thunk_func_800E1500(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E1500(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E1500 = { "func_800E1500", 0x800E1500u, "iii", 'v', 32, pp_thunk_func_800E1500, 'g' };
