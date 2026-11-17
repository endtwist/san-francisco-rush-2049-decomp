/*
 * sound_pitch_diff_halved — x coordinate for centring a string (the name does
 * not match).
 *
 * Returns arg1 minus half the pixel width of the string arg0 in the current font
 * (text_width), as an s16: the x at which the string starts if it is to be
 * centred on arg1.
 *
 * ROM: 0x800B71A0 (52 bytes)
 */
#include "pp_rt.h"

s16 pp_sound_pitch_diff_halved(u32 arg0, s16 arg1);

s16 pp_sound_pitch_diff_halved(u32 arg0, s16 arg1)
{
    {
        u32 new_var;
        new_var = (u32)(s32)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(arg0), pp_ai((u32)-1));
        return (s16)((u32)arg1 - (new_var >> 1));
    }
}

PPRet pp_thunk_sound_pitch_diff_halved(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_sound_pitch_diff_halved(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_sound_pitch_diff_halved = { "sound_pitch_diff_halved", 0x800B71A0u, "ii", 'i', 16, pp_thunk_sound_pitch_diff_halved, 'g' };
