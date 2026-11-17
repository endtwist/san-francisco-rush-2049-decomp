/*
 * sndFXStartEx — MusyX API: starts a sound effect.
 *
 * When the engine is running, calls synthFXStart() under the engine lock
 * with the effect id, volume and pan (255 selects the effect's own default)
 * and returns the new voice id, or -1.
 *
 * ROM: 0x80020174 (92 bytes)
 */
#include "pp_rt.h"

s32 pp_sndFXStartEx(u16 item, u8 channel, u8 value);

s32 pp_sndFXStartEx(u16 item, u8 channel, u8 value)
{
    {
        s32 result;
        result = -1;
        if (pp_ld_u8(0x8002C630u))
            {
                pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
                result = (s32)pp_call_i(0x8001B1D0u, "iii", "synthFXStart", 3, pp_ai(item), pp_ai(channel), pp_ai(value));
                pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
            }
        return result;
    }
}

PPRet pp_thunk_sndFXStartEx(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_sndFXStartEx((u16)a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_sndFXStartEx = { "sndFXStartEx", 0x80020174u, "iii", 'i', 32, pp_thunk_sndFXStartEx, 'g' };
