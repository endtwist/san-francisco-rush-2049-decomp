/*
 * snd_fx_surround_pan — MusyX API: sets a sound effect voice's surround pan
 * (synth_fx_set_span) under the engine lock; returns -1 if the engine is not
 * running.
 *
 * ROM: 0x8001FF4C (84 bytes)
 */
#include "pp_rt.h"

s32 pp_snd_fx_surround_pan(u32 identifier, u8 value);

s32 pp_snd_fx_surround_pan(u32 identifier, u8 value)
{
    {
        s32 result;
        result = -1;
        if (pp_ld_u8(0x8002C630u))
            {
                pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
                result = (s32)pp_call_i(0x8001B3A0u, "ii", "synth_fx_set_span", 2, pp_ai(identifier), pp_ai(value));
                pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
            }
        return result;
    }
}

PPRet pp_thunk_snd_fx_surround_pan(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_snd_fx_surround_pan(a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_snd_fx_surround_pan = { "snd_fx_surround_pan", 0x8001FF4Cu, "ii", 'i', 32, pp_thunk_snd_fx_surround_pan, 'g' };
