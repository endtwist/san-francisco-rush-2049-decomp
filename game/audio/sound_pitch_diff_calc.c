/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sound_pitch_diff_calc
 *   ROM addr : 0x800B7170   size: 48 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/sound_pitch_diff_calc.c (byte-matched; lock src/blob/sound_pitch_diff_calc.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/sound_pitch_diff_calc.c (see docs/058). */
#include "pp_rt.h"

s16 pp_sound_pitch_diff_calc(u32 arg0, s16 arg1);

/* sound_pitch_diff_calc @ 0x800B7170: mechanically ported by port.py */
s16 pp_sound_pitch_diff_calc(u32 arg0, s16 arg1)
{
    {
        return ((s16)(((((s32)(arg1)) - ((s32)pp_call_i(0x800B3FA4u, "ii", "object_manager_update", 2, pp_ai((u32)(arg0)), pp_ai((u32)((-1)))))))));
    }
}

PPRet pp_thunk_sound_pitch_diff_calc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_sound_pitch_diff_calc((u32)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_sound_pitch_diff_calc = { "sound_pitch_diff_calc", 0x800B7170u, "ii", 'i', 16, pp_thunk_sound_pitch_diff_calc, 'g' };
