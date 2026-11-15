/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D03AC
 *   ROM addr : 0x800D03AC   size: 48 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800D03AC.c (byte-matched; lock src/blob/func_800D03AC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D03AC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800D03AC(u32 a0);

/* func_800D03AC @ 0x800D03AC: mechanically ported by port.py */
void pp_func_800D03AC(u32 a0)
{
    {
        pp_st_s16((a0 + 2000 /*.out*/), pp_f2i_s16(((pp_ld_f32((a0 + 1032 /*.f*/)) * pp_ld_f32(0x8012412Cu)) * pp_ld_f32(0x80124130u))));
    }
}

PPRet pp_thunk_func_800D03AC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D03AC((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D03AC = { "func_800D03AC", 0x800D03ACu, "i", 'v', 32, pp_thunk_func_800D03AC, 'g' };
