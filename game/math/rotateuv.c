/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sound_position_set
 *   ROM addr : 0x800D03DC   size: 72 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/sound_position_set.c (byte-matched; lock src/blob/sound_position_set.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/rotateuv.c (see docs/058). */
#include "pp_rt.h"

void pp_rotateuv(u32 arg0, u32 arg1);

/* sound_position_set @ 0x800D03DC: mechanically ported by port.py */
void pp_rotateuv(u32 arg0, u32 arg1)
{
    {
        pp_call_v(0x80090E9Cu, "fi", "mat3_rotate_y", 2, pp_af(pp_ld_f32(arg0 + 4 * 1u)), pp_ai(arg1));
        pp_call_v(0x80090F44u, "fi", "mat3_rotate_x", 2, pp_af(pp_ld_f32(arg0 + 0 * 1u)), pp_ai(arg1));
        pp_call_v(0x8009EA68u, "fi", "mat3_rotate_z", 2, pp_af(pp_ld_f32(arg0 + 8 * 1u)), pp_ai(arg1));
    }
}

PPRet pp_thunk_rotateuv(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_rotateuv(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_rotateuv = { "rotateuv", 0x800D03DCu, "ii", 'v', 32, pp_thunk_rotateuv, 'g' };
