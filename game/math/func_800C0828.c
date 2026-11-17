/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800C0828
 *   ROM addr : 0x800C0828   size: 52 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/func_800C0828.c (byte-matched; lock src/blob/func_800C0828.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/func_800C0828.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800C0828(u32 a);

/* func_800C0828 @ 0x800C0828: mechanically ported by port.py */
void pp_func_800C0828(u32 a)
{
    {
        f32 t;
        t = pp_ld_f32(a + 1 * 4u);
        pp_st_f32(a + 1 * 4u, pp_ld_f32(a + 3 * 4u));
        pp_st_f32(a + 3 * 4u, t);
        t = pp_ld_f32(a + 2 * 4u);
        pp_st_f32(a + 2 * 4u, pp_ld_f32(a + 6 * 4u));
        pp_st_f32(a + 6 * 4u, t);
        t = pp_ld_f32(a + 5 * 4u);
        pp_st_f32(a + 5 * 4u, pp_ld_f32(a + 7 * 4u));
        pp_st_f32(a + 7 * 4u, t);
    }
}

PPRet pp_thunk_func_800C0828(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800C0828(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800C0828 = { "func_800C0828", 0x800C0828u, "i", 'v', 32, pp_thunk_func_800C0828, 'g' };
