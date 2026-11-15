/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sound_pitch_diff_halved
 *   ROM addr : 0x800B71A0   size: 52 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/sound_pitch_diff_halved.c (byte-matched; lock src/blob/sound_pitch_diff_halved.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/sound_pitch_diff_halved.c (see docs/058). */
#include "pp_rt.h"

s16 pp_sound_pitch_diff_halved(u32 arg0, s16 arg1);

/* sound_pitch_diff_halved @ 0x800B71A0: mechanically ported by port.py */
s16 pp_sound_pitch_diff_halved(u32 arg0, s16 arg1)
{
    {
        u32 new_var;
        (new_var = (u32)(((u32)(((s32)pp_call_i(0x800B3FA4u, "ii", "object_manager_update", 2, pp_ai((u32)(arg0)), pp_ai((u32)((-1)))))))));
        return ((s16)(((((u32)(arg1)) - ((new_var >> 1))))));
    }
}

PPRet pp_thunk_sound_pitch_diff_halved(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_sound_pitch_diff_halved((u32)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_sound_pitch_diff_halved = { "sound_pitch_diff_halved", 0x800B71A0u, "ii", 'i', 16, pp_thunk_sound_pitch_diff_halved, 'g' };
