/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : accelerations
 *   ROM addr : 0x800E1540   size: 96 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800E1540.c (byte-matched; lock src/blob/func_800E1540.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/accelerations.c (see docs/058). */
#include "pp_rt.h"

void pp_accelerations(u32 arg0);

/* accelerations @ 0x800E1540: mechanically ported by port.py */
void pp_accelerations(u32 arg0)
{
    {
        f32 t;
        t = pp_ld_f32(0x80142764u) / pp_ld_f32(arg0 + (u32)pp_div_s32(1468, 4) * 4u);
        pp_st_f32(arg0 + (u32)pp_div_s32(40, 4) * 4u, pp_ld_f32(arg0 + (u32)pp_div_s32(16, 4) * 4u) * t);
        pp_st_f32(arg0 + (u32)pp_div_s32(44, 4) * 4u, pp_ld_f32(arg0 + (u32)pp_div_s32(20, 4) * 4u) * t);
        pp_st_f32(arg0 + (u32)pp_div_s32(48, 4) * 4u, pp_ld_f32(arg0 + (u32)pp_div_s32(24, 4) * 4u) * t);
        pp_call_v(0x800E1500u, "iii", "calcaa", 3, pp_ai(arg0), pp_ai(arg0 + 7 * 4u), pp_ai(arg0 + 13 * 4u));
    }
}

PPRet pp_thunk_accelerations(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_accelerations(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_accelerations = { "accelerations", 0x800E1540u, "i", 'v', 32, pp_thunk_accelerations, 'g' };
