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
#include "state.h"
#include "rom_calls.h"

s32 pp_sndFXStartEx(u16 item, u8 channel, u8 value);

s32 pp_sndFXStartEx(u16 item, u8 channel, u8 value)
{
    {
        s32 result;
        result = -1;
        if (LD(snd_engine.initialized))
            {
                hwDisableIrq();
                result = synthFXStart(item, channel, value);
                hwEnableIrq();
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
