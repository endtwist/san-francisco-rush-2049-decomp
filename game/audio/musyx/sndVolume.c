/*
 * sndVolume — MusyX API: fades the volume of group `mode` to `channel` over
 * `duration` with synthVolume, under the engine lock, if the engine is
 * running.
 *
 * ROM: 0x8002043C (88 bytes)
 */
#include "native/types.h"
#include "musyx.h"


void sndVolume(u8 channel, u16 duration, u8 mode)
{
    if (snd_engine.initialized) {
        hwDisableIrq();
        synthVolume(channel, duration, mode, 0, 0);
        hwEnableIrq();
    }
}
