/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E30F4
 *   ROM addr : 0x800E30F4   size: 72 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800E30F4.c (byte-matched; lock src/blob/func_800E30F4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/func_800E30F4.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E30F4(u32 arg0);

/* func_800E30F4 @ 0x800E30F4: mechanically ported by port.py */
void pp_func_800E30F4(u32 arg0)
{
    {
        f32 temp_f0;
        s16 temp_v0;
        temp_v0 = pp_ld_s16(arg0 + 1012 * 1u);
        if (temp_v0 < 4)
            {
                temp_f0 = pp_ld_f32(arg0 + 1812 * 1u);
                if (pp_ld_f32(arg0 + 1624 * 1u) < temp_f0)
                    {
                        pp_st_s16(arg0 + 1012 * 1u, (s16)(temp_v0 + 1));
                        pp_st_f32(arg0 + 1624 * 1u, temp_f0 + 1.0f);
                    }
            }
    }
}

PPRet pp_thunk_func_800E30F4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E30F4(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E30F4 = { "func_800E30F4", 0x800E30F4u, "i", 'v', 32, pp_thunk_func_800E30F4, 'g' };
