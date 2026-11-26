/*
 * snd_fx_panning — MusyX API: sets a sound effect voice's pan
 * (synth_fx_set_pan) under the engine lock; returns -1 if the engine is not
 * running.
 *
 * ROM: 0x8001FFF4 (84 bytes)
 */
#include "native/types.h"
#include "musyx.h"


s32 snd_fx_panning(u32 identifier, u8 value)
{
    s32 result;
    result = -1;
    if (snd_engine.initialized) {
        hwDisableIrq();
        result = synth_fx_set_pan(identifier, value);
        hwEnableIrq();
    }
    return result;
}
