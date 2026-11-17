/*
 * sndFXKeyOff — MusyX API: keys off a sound effect voice.
 *
 * When the engine is running, calls synthSendKeyOff() under the engine lock
 * and returns its result; otherwise returns -1.
 *
 * ROM: 0x8001FE58 (76 bytes)
 */
#include "pp_rt.h"

s32 pp_sndFXKeyOff(u32 identifier);

s32 pp_sndFXKeyOff(u32 identifier)
{
    {
        s32 result;
        result = -1;
        if (pp_ld_u8(0x8002C630u))
            {
                pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
                result = (s32)pp_call_i(0x8001B8C4u, "i", "synthSendKeyOff", 1, pp_ai(identifier));
                pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
            }
        return result;
    }
}

PPRet pp_thunk_sndFXKeyOff(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_sndFXKeyOff(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_sndFXKeyOff = { "sndFXKeyOff", 0x8001FE58u, "i", 'i', 32, pp_thunk_sndFXKeyOff, 'g' };
