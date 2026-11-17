/*
 * snd_fx_panning — MusyX API: sets a sound effect voice's pan
 * (synth_fx_set_pan) under the engine lock; returns -1 if the engine is not
 * running.
 *
 * ROM: 0x8001FFF4 (84 bytes)
 */
#include "pp_rt.h"

s32 pp_snd_fx_panning(u32 identifier, u8 value);

s32 pp_snd_fx_panning(u32 identifier, u8 value)
{
    {
        s32 result;
        result = -1;
        if (pp_ld_u8(0x8002C630u))
            {
                pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
                result = (s32)pp_call_i(0x8001B29Cu, "ii", "synth_fx_set_pan", 2, pp_ai(identifier), pp_ai(value));
                pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
            }
        return result;
    }
}

PPRet pp_thunk_snd_fx_panning(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_snd_fx_panning(a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_snd_fx_panning = { "snd_fx_panning", 0x8001FFF4u, "ii", 'i', 32, pp_thunk_snd_fx_panning, 'g' };
