/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800AF844
 *   ROM addr : 0x800AF844   size: 124 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800AF844.c (byte-matched; lock src/blob/func_800AF844.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/func_800AF844.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800AF844(u32 p);

/* func_800AF844 @ 0x800AF844: mechanically ported by port.py */
void pp_func_800AF844(u32 p)
{
    {
        s32 i;
        u32 d = pp_ld_u32(p + 0 /*.dest*/);
        for (i = 0; i < 3; i++)
            {
                pp_st_f32(d + 16 /*.midpoint*/ + (u32)i * 4u, (pp_ld_f32(p + 4 /*.first*/ + (u32)i * 4u) + pp_ld_f32(p + 16 /*.second*/ + (u32)i * 4u)) * 0.5f);
            }
        pp_st_u32(d + 32 /*.ready*/, 1);
        pp_st_u32(p + 0 /*.dest*/, 0);
    }
}

PPRet pp_thunk_func_800AF844(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800AF844(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800AF844 = { "func_800AF844", 0x800AF844u, "i", 'v', 32, pp_thunk_func_800AF844, 'g' };
