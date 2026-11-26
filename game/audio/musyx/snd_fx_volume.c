/*
 * snd_fx_volume — MusyX API: sets a sound effect voice's volume
 * (synth_fx_set_volume) under the engine lock; returns -1 if the engine is
 * not running.
 *
 * ROM: 0x8001FEA4 (84 bytes)
 */
#include "native/types.h"
#include "musyx.h"


s32 snd_fx_volume(u32 identifier, u8 value)
{
    s32 result;
    result = -1;
    if (snd_engine.initialized) {
        hwDisableIrq();
        result = synth_fx_set_volume(identifier, value);
        hwEnableIrq();
    }
    return result;
}
