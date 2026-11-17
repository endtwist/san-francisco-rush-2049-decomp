/*
 * sound_pitch_diff_calc — x coordinate for right-aligning a string (the name
 * does not match).
 *
 * Returns arg1 minus the pixel width of the string arg0 in the current font
 * (text_width), as an s16: the x at which the string starts if it is to end at
 * arg1.
 *
 * ROM: 0x800B7170 (48 bytes)
 */
#include "pp_rt.h"

s16 pp_sound_pitch_diff_calc(u32 arg0, s16 arg1);

s16 pp_sound_pitch_diff_calc(u32 arg0, s16 arg1)
{
    {
        return (s16)(arg1 - (s32)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(arg0), pp_ai((u32)-1)));
    }
}

PPRet pp_thunk_sound_pitch_diff_calc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_sound_pitch_diff_calc(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_sound_pitch_diff_calc = { "sound_pitch_diff_calc", 0x800B7170u, "ii", 'i', 16, pp_thunk_sound_pitch_diff_calc, 'g' };
