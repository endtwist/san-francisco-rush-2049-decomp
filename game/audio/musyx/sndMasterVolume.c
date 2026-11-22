/*
 * sndMasterVolume — MusyX API: fades the master volume of the music group
 * (21) and/or the sound effect group (22).
 *
 * When the engine is running, calls synthVolume under the engine lock with
 * the target volume and duration for each group whose flag (`first` for
 * music, `second` for effects) is non-zero.
 *
 * ROM: 0x80020494 (132 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
void pp_hwDisableIrq(void);
void pp_hwEnableIrq(void);
void pp_synthVolume(u8 volume, u16 time, u8 vGroup, u8 seqMode, u32 seqId);

void pp_sndMasterVolume(u8 channel, u16 duration, u8 first, u8 second);

void pp_sndMasterVolume(u8 channel, u16 duration, u8 first, u8 second)
{
    if (snd_engine.initialized) {
        pp_hwDisableIrq();
        if (first)
            pp_synthVolume(channel, duration, 21, 0, 0);
        if (second)
            pp_synthVolume(channel, duration, 22, 0, 0);
        pp_hwEnableIrq();
    }
}
