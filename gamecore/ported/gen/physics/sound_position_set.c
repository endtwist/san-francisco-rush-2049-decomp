/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sound_position_set
 *   ROM addr : 0x800D03DC   size: 72 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/sound_position_set.c (byte-matched; lock src/blob/sound_position_set.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/sound_position_set.c (see docs/058). */
#include "pp_rt.h"

void pp_sound_position_set(u32 arg0, u32 arg1);

/* sound_position_set @ 0x800D03DC: mechanically ported by port.py */
void pp_sound_position_set(u32 arg0, u32 arg1)
{
    {
        pp_call_v(0x80090E9Cu, "fi", "func_80090E9C", 2, pp_af(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u)))))), pp_ai((u32)(arg1)));
        pp_call_v(0x80090F44u, "fi", "func_80090F44", 2, pp_af(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((0)) * 1u)))))), pp_ai((u32)(arg1)));
        pp_call_v(0x8009EA68u, "fi", "func_8009EA68", 2, pp_af(pp_ld_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((8)) * 1u)))))), pp_ai((u32)(arg1)));
    }
}

PPRet pp_thunk_sound_position_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sound_position_set((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_sound_position_set = { "sound_position_set", 0x800D03DCu, "ii", 'v', 32, pp_thunk_sound_position_set, 'g' };
