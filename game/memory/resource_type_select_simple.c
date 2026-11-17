/*
 * resource_type_select_simple — plays one of two sounds by a bit mask.
 *
 * Plays sound 46 when bit 1 of arg0 is set, otherwise sound 38, with
 * snd_play(sound, 0, 1, 0).
 *
 * ROM: 0x800FEC60 (60 bytes)
 */
#include "pp_rt.h"

void pp_resource_type_select_simple(s32 arg0);

/* resource_type_select_simple @ 0x800FEC60 */
void pp_resource_type_select_simple(s32 arg0)
{
    {
        s32 var_a0;
        if (arg0 & 1)
            {
                var_a0 = 46;
            }
        else
            {
                var_a0 = 38;
            }
        (s32)pp_call_i(0x80092360u, "iiii", "snd_play", 4, pp_ai((u32)var_a0), pp_ai(0), pp_ai(1), pp_ai(0u));
    }
}

PPRet pp_thunk_resource_type_select_simple(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_resource_type_select_simple((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_resource_type_select_simple = { "resource_type_select_simple", 0x800FEC60u, "i", 'v', 32, pp_thunk_resource_type_select_simple, 'g' };
