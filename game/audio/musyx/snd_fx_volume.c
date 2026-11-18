/*
 * snd_fx_volume — MusyX API: sets a sound effect voice's volume
 * (synth_fx_set_volume) under the engine lock; returns -1 if the engine is
 * not running.
 *
 * ROM: 0x8001FEA4 (84 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

s32 pp_snd_fx_volume(u32 identifier, u8 value);

s32 pp_snd_fx_volume(u32 identifier, u8 value)
{
    {
        s32 result;
        result = -1;
        if (LD(snd_engine.initialized))
            {
                hwDisableIrq();
                result = synth_fx_set_volume(identifier, value);
                hwEnableIrq();
            }
        return result;
    }
}

PPRet pp_thunk_snd_fx_volume(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_snd_fx_volume(a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_snd_fx_volume = { "snd_fx_volume", 0x8001FEA4u, "ii", 'i', 32, pp_thunk_snd_fx_volume, 'g' };
