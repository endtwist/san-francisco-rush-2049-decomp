/*
 * sndMasterVolume — MusyX API: fades the master volume of the music group
 * (21) and/or the sound effect group (22).
 *
 * When the engine is running, calls synthVolume() under the engine lock with
 * the target volume and duration for each group whose flag (`first` for
 * music, `second` for effects) is non-zero.
 *
 * ROM: 0x80020494 (132 bytes)
 */
#include "pp_rt.h"

void pp_sndMasterVolume(u8 channel, u16 duration, u8 first, u8 second);

void pp_sndMasterVolume(u8 channel, u16 duration, u8 first, u8 second)
{
    {
        if (pp_ld_u8(0x8002C630u))
            {
                pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
                if (first)
                    pp_call_v(0x8001B9F8u, "iiiii", "synthVolume", 5, pp_ai(channel), pp_ai(duration), pp_ai(21), pp_ai(0), pp_ai(0));
                if (second)
                    pp_call_v(0x8001B9F8u, "iiiii", "synthVolume", 5, pp_ai(channel), pp_ai(duration), pp_ai(22), pp_ai(0), pp_ai(0));
                pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
            }
    }
}

PPRet pp_thunk_sndMasterVolume(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sndMasterVolume((u8)a[0].v.i, (u16)a[1].v.i, (u8)a[2].v.i, (u8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_sndMasterVolume = { "sndMasterVolume", 0x80020494u, "iiii", 'v', 32, pp_thunk_sndMasterVolume, 'g' };
