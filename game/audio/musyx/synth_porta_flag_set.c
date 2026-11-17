/*
 * synth_porta_flag_set — MusyX synth: stores the portamento-active byte for
 * (channel, set), at 0x800560C0 + set * 16 + channel, or at 0x80056140 +
 * channel when set is 255.
 *
 * ROM: 0x80020FDC (76 bytes)
 */
#include "pp_rt.h"

void pp_synth_porta_flag_set(u8 channel, u8 set, u8 value);

void pp_synth_porta_flag_set(u8 channel, u8 set, u8 value)
{
    {
        if (set != 255)
            {
                pp_st_u8(0x800560C0u + set * 16u + channel * 1u, value);
            }
        else
            {
                pp_st_u8(0x80056140u + channel * 1u, value);
            }
    }
}

PPRet pp_thunk_synth_porta_flag_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_synth_porta_flag_set((u8)a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_synth_porta_flag_set = { "synth_porta_flag_set", 0x80020FDCu, "iii", 'v', 32, pp_thunk_synth_porta_flag_set, 'g' };
