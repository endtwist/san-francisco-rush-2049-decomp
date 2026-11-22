/*
 * snd_fx_surround_pan — MusyX API: sets a sound effect voice's surround pan
 * (synth_fx_set_span) under the engine lock; returns -1 if the engine is not
 * running.
 *
 * ROM: 0x8001FF4C (84 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"
void pp_hwDisableIrq(void);
void pp_hwEnableIrq(void);
s32 pp_synth_fx_set_span(u32 identifier, u8 value);

s32 pp_snd_fx_surround_pan(u32 identifier, u8 value);

s32 pp_snd_fx_surround_pan(u32 identifier, u8 value)
{
    s32 result;
    result = -1;
    if (snd_engine.initialized) {
        pp_hwDisableIrq();
        result = pp_synth_fx_set_span(identifier, value);
        pp_hwEnableIrq();
    }
    return result;
}

PPRet pp_thunk_snd_fx_surround_pan(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_snd_fx_surround_pan(a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_snd_fx_surround_pan = { "snd_fx_surround_pan", 0x8001FF4Cu, "ii", 'i', 32, pp_thunk_snd_fx_surround_pan, 'g' };
