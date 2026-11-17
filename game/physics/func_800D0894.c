/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D0894
 *   ROM addr : 0x800D0894   size: 80 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800D0894.c (byte-matched; lock src/blob/func_800D0894.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/func_800D0894.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800D0894(u32 arg0);

/* func_800D0894 @ 0x800D0894: mechanically ported by port.py */
void pp_func_800D0894(u32 arg0)
{
    {
        u32 temp_v0;
        temp_v0 = pp_ld_u32(arg0 + 0 * 1u);
        pp_st_f32(arg0 + 964 * 1u, (5.4e2f / pp_ld_f32(temp_v0 + 80 * 1u)) * pp_ld_f32(0x80124134u));
        pp_st_f32(arg0 + 968 * 1u, (pp_ld_f32(temp_v0 + 84 * 1u) * pp_ld_f32(temp_v0 + 80 * 1u)) / (pp_ld_f32(arg0 + 1468 * 1u) * (pp_ld_f32(temp_v0 + 144 * 1u) / pp_ld_f32(arg0 + 1480 * 1u))));
    }
}

PPRet pp_thunk_func_800D0894(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D0894(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D0894 = { "func_800D0894", 0x800D0894u, "i", 'v', 32, pp_thunk_func_800D0894, 'g' };
