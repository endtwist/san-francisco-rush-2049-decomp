/*
 * sndVolume — MusyX API: fades the volume of group `mode` to `channel` over
 * `duration` with synthVolume, under the engine lock, if the engine is
 * running.
 *
 * ROM: 0x8002043C (88 bytes)
 */
#include "native/types.h"
#include "musyx.h"


void pp_sndVolume(u8 channel, u16 duration, u8 mode)
{
    if (snd_engine.initialized) {
        pp_hwDisableIrq();
        pp_synthVolume(channel, duration, mode, 0, 0);
        pp_hwEnableIrq();
    }
}
