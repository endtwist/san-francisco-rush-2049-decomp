/*
 * snd_fx_panning — MusyX API: sets a sound effect voice's pan
 * (synth_fx_set_pan) under the engine lock; returns -1 if the engine is not
 * running.
 *
 * ROM: 0x8001FFF4 (84 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
void pp_hwDisableIrq(void);
void pp_hwEnableIrq(void);
s32 pp_synth_fx_set_pan(u32 identifier, u8 value);

s32 pp_snd_fx_panning(u32 identifier, u8 value);

s32 pp_snd_fx_panning(u32 identifier, u8 value)
{
    s32 result;
    result = -1;
    if (snd_engine.initialized) {
        pp_hwDisableIrq();
        result = pp_synth_fx_set_pan(identifier, value);
        pp_hwEnableIrq();
    }
    return result;
}
