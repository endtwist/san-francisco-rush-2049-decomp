/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800C4180
 *   ROM addr : 0x800C4180   size: 128 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800C4180.c (byte-matched; lock src/blob/func_800C4180.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800C4180.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800C4180(u32 m, u32 out);

/* func_800C4180 @ 0x800C4180: mechanically ported by port.py */
void pp_func_800C4180(u32 m, u32 out)
{
    {
        f32 x = (f32)(pp_ld_f32((m + (u32)(6) * 4u)));
        if (((fabsf(x) < pp_ld_f32(0x80123F80u)) && (fabsf(pp_ld_f32((m + (u32)(8) * 4u))) < pp_ld_f32(0x80123F80u))))
            {
                pp_st_f32(out, pp_call_f(0x8008C768u, "ff", "func_8008C768", 2, pp_af(pp_ld_f32((m + (u32)(2) * 4u))), pp_af(pp_ld_f32((m + (u32)(0) * 4u)))));
            }
        else
            {
                pp_st_f32(out, pp_call_f(0x8008C768u, "ff", "func_8008C768", 2, pp_af((-x)), pp_af(pp_ld_f32((m + (u32)(8) * 4u)))));
            }
    }
}

PPRet pp_thunk_func_800C4180(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800C4180((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800C4180 = { "func_800C4180", 0x800C4180u, "ii", 'v', 32, pp_thunk_func_800C4180, 'g' };
