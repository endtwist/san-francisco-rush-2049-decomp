/*
 * menu_input_sound_updown — plays one of two menu navigation sounds.
 *
 * The argument is a pad button mask. If bit 0x400 is set sound 40 is played,
 * otherwise sound 39, both through snd_play. The audio options screen calls it
 * on the up/down presses (0x400 / 0x800).
 *
 * ROM: 0x800B5F4C (60 bytes)
 */
#include "pp_rt.h"

void pp_menu_input_sound_updown(s32 arg0);

void pp_menu_input_sound_updown(s32 arg0)
{
    {
        s32 var_a0;
        if (arg0 & 1024)
            {
                var_a0 = 40;
            }
        else
            {
                var_a0 = 39;
            }
        (s32)pp_call_i(0x80092360u, "iiii", "snd_play", 4, pp_ai((u32)var_a0), pp_ai(0), pp_ai(1), pp_ai(0u));
    }
}

PPRet pp_thunk_menu_input_sound_updown(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_menu_input_sound_updown((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_menu_input_sound_updown = { "menu_input_sound_updown", 0x800B5F4Cu, "i", 'v', 32, pp_thunk_menu_input_sound_updown, 'g' };
