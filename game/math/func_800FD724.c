/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800FD724
 *   ROM addr : 0x800FD724   size: 48 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800FD724.c (byte-matched; lock src/blob/func_800FD724.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800FD724.c (see docs/058). */
#include "pp_rt.h"

f32 pp_func_800FD724(u32 a, u32 b);

/* func_800FD724 @ 0x800FD724: mechanically ported by port.py */
f32 pp_func_800FD724(u32 a, u32 b)
{
    {
        return ((((pp_ld_f32((a + (u32)(0) * 4u)) * pp_ld_f32((b + (u32)(3) * 4u))) + (pp_ld_f32((a + (u32)(1) * 4u)) * pp_ld_f32((b + (u32)(4) * 4u))))) + (pp_ld_f32((a + (u32)(2) * 4u)) * pp_ld_f32((b + (u32)(5) * 4u))));
    }
}

PPRet pp_thunk_func_800FD724(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_800FD724((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800FD724 = { "func_800FD724", 0x800FD724u, "ii", 'f', 32, pp_thunk_func_800FD724, 'g' };
