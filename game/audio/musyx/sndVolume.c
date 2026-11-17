/*
 * sndVolume — MusyX API: fades the volume of group `mode` to `channel` over
 * `duration` with synthVolume(), under the engine lock, if the engine is
 * running.
 *
 * ROM: 0x8002043C (88 bytes)
 */
#include "pp_rt.h"

void pp_sndVolume(u8 channel, u16 duration, u8 mode);

void pp_sndVolume(u8 channel, u16 duration, u8 mode)
{
    {
        if (pp_ld_u8(0x8002C630u))
            {
                pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
                pp_call_v(0x8001B9F8u, "iiiii", "synthVolume", 5, pp_ai(channel), pp_ai(duration), pp_ai(mode), pp_ai(0), pp_ai(0));
                pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
            }
    }
}

PPRet pp_thunk_sndVolume(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sndVolume((u8)a[0].v.i, (u16)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_sndVolume = { "sndVolume", 0x8002043Cu, "iii", 'v', 32, pp_thunk_sndVolume, 'g' };
